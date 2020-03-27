//
//                           SimuLTE
//
// This file is part of a software released under the license included in file
// "license.pdf". This license can be also found at http://www.ltesimulator.com/
// The above file and the present reference are part of the software itself,
// and cannot be removed from it.
//

#include <cmath>
#include "apps/mec/Controller/MEController.h"
#include <string.h>
#include <list>


#define round(x) floor((x) + 0.5)

Define_Module(MEController);

SimTime MEController::packetQueueTime;
std::map<MEController::CarPacKey,carPacket*> MEController::cPackQ;

double MEController::TmpAccCalcTime[10][10];
double MEController::TmpAccParams[10][10];

double MEController::accParams[10];

double MEController::speedParams[10];
double MEController::spaceParams[10];

double MEController::maxAcc=0;


std::vector<inet::L3Address> MEController::SendTo;


double MEController::velHistTime[10];
double MEController::velHistVal[10];

double MEController::accHistVal[10];
double MEController::accCalcTime[10];

double MEController::PL_Acc;
double MEController::PL_Vel;

double MEController::c1 = 0.5;
double MEController::eta = 1.0;//damping ratio
double MEController::omega = 0.2;//controller bandwidth
double MEController::platoon_gap = 5.0;
double MEController::head_Time = 1.5;
double MEController::lambda = 0.1;
double MEController::wanted_Speed[5];

MEController::MEController(){
    ControlData = nullptr;
    stopSimulation = nullptr;
}

MEController::~MEController(){
    cancelAndDelete(ControlData);
    cancelAndDelete(stopSimulation);
}

void MEController::initialize(int stage)
{
    EV << "MEController::initialize: stage " << stage << endl;

    cSimpleModule::initialize(stage);

    if (stage != inet::INITSTAGE_APPLICATION_LAYER)
        return;
    wanted_Speed[0]=30;
    wanted_Speed[1]=30;
    wanted_Speed[2]=30;
    wanted_Speed[3]=30;
    wanted_Speed[4]=30;

    initTraffic_ = new cMessage("initTraffic");
    initTraffic();
    packetQueueTime=NULL;
}

void MEController::initTraffic(){
    ueSimbolicAddress = (char*)par("ueSimbolicAddress").stringValue();
    meHostSimbolicAddress = (char*)par("meHostSimbolicAddress").stringValue();
    destAddress_ = inet::L3AddressResolver().resolve(ueSimbolicAddress);
    cModule* destModule = getModuleByPath(par("ueSimbolicAddress").stringValue());
    if (destModule == NULL){
        // this might happen when users are created dynamically
        EV << simTime() << " MEController::initTraffic - destination " << destAddress_.str() << " not found" << endl;

        simtime_t offset = 0.01; // TODO check value
        scheduleAt(simTime() + SimTime(100, SIMTIME_MS), initTraffic_);
        EV << simTime() << " MEController::initTraffic - the node will retry to initialize traffic in " << offset << " seconds " << endl;
    }else{
        delete initTraffic_;
        SendTo.push_back(destAddress_);

        selfSource_ = new cMessage("AllByMyself");
        scheduleAt(simTime() + SimTime(100, SIMTIME_MS), selfSource_);
    }
}

void MEController::handleMessage(cMessage *msg){
    double now_U;
    double alpha1 = 1.00 - c1;
    double alpha2 = c1;
    double alpha5 = -(omega*omega);
    double alpha4 = -(c1*omega*(eta + sqrt(eta*eta-1)));
    double alpha3 = -((2*eta-(c1*(eta + sqrt(eta*eta-1))))*omega);

    if (msg->isSelfMessage()){
        if (!strcmp(msg->getName(), "ControlData") && cPackQ.size()>0){
            int breakAT;bool blnCoalese=true;int currentCarID;int waitCounter=0;
            double carSpace;double carSpeed;SimTime runAT = simTime();std::string strRead="";double TransAvg=0;int avgCount=1;
            std::list< std::map<CarPacKey,carPacket*>::iterator> iteratorList;

            filterSendingMap(cPackQ);

            EV << simTime() << " MEController::handler om cPackQ Size after Filter = [" << cPackQ.size() << "] \n";

            for(std::map<MEController::CarPacKey,carPacket*>::iterator it=cPackQ.begin(); it!=cPackQ.end();++it){
                double TmpAccHistVal[10];
                double TmpVelHistVal[10];
                double TmpSpaceParams[10];
                double acc_ahead = 0.00;double speed_ahead = 0.00;double timeDiff = 0.00;double accAT;
                carPacket* carPack = it->second;

                currentCarID = carPack->getCarID();
                strRead=strRead+std::to_string(currentCarID)+";";

                EV << simTime() << " MEController::handler om: Car with IP: " << destAddress_.str() << " , packet-@ - " << carPack->getReadTime() << " , currentCarID - " << currentCarID << endl;

                carSpace = carPack->getHowFar();
                carSpeed = carPack->getCarSpeed();


                if((int)carPack->getRelVel()==0 && (int)carSpace==-1){
                    if((int)simTime().dbl()<370){
                        now_U = wanted_Speed[(int)(simTime().dbl()/90)];
                    }else{
                        now_U = wanted_Speed[0];
                    }
                    PL_Vel = carSpeed;
                    PL_Acc = carPack->getCarAcc();
                }else{
                    if((simTime().dbl()-carPack->getReadTime())>3){ //don't use old information
                        cleanSendingMap(it);if(cPackQ.empty()) break;
                        continue;
                    }
                    acc_ahead = accHistVal[currentCarID-1];
                    speed_ahead = velHistVal[currentCarID-1];

                    timeDiff = simTime().dbl()-carPack->getReadTime();
                    if(timeDiff>0.00){
                        carSpeed = carSpeed + (timeDiff*carPack->getCarAcc());
                        speed_ahead = speed_ahead+(acc_ahead*(simTime().dbl()-accCalcTime[currentCarID-1]));
                        carSpace = carSpace + ((speed_ahead-carSpeed)*timeDiff);
                    }

                    now_U = (alpha1*acc_ahead)+(alpha2*PL_Acc)+(alpha3*(carSpeed-speed_ahead))+(alpha4*(carSpeed-PL_Vel))+(alpha5*(platoon_gap-carSpace));


                    TransAvg=(TransAvg+(simTime().dbl()-carPack->getReadTime()))/avgCount;avgCount++;
                    if((((carSpeed-speed_ahead)*TransAvg)*2 > (carSpace*0.5)) || (simTime().dbl()-carPack->getReadTime() > 0.3)){
                        blnCoalese = false;
                    }

                    if(now_U>2.5) now_U = 2.5;//Ensure acceleration is not higher than max acceleration for vehicle type
                    if(now_U<-2.5) now_U = -2.5;//Ensure decceleration is not higher than max decceleration for vehicle type
                }

                accHistVal[currentCarID] = carPack->getCarAcc();//(carSpeed-velHistVal[carID])/(carPack->getReadTime()-(velHistTime[carID]));//carPack->getCarAcc();
                velHistTime[currentCarID] = carPack->getReadTime();
                velHistVal[currentCarID] = carSpeed;
                spaceParams[currentCarID] = carSpace;
                accCalcTime[currentCarID] = simTime().dbl();
                accParams[currentCarID]= now_U;

                EV << simTime() << " MEController::handler om Car[" << currentCarID << "] @ simTime = " << carPack->getReadTime() << "\n";
                EV << simTime() << " MEController::handler om Car[" << currentCarID << "] acc_ahead = " << acc_ahead << ", speed_ahead = " << speed_ahead << ", carSpeed = " << carSpeed << ", PL_Vel = " << PL_Vel << ", carSpace = " << carSpace <<"\n";
                EV << simTime() << " MEController::handler om Car[" << currentCarID << "] Now_U = " << now_U << "\n";

                for(int i=0;i<SendTo.size();i++){
                    TmpAccHistVal[i] = accHistVal[i];
                    TmpVelHistVal[i] = velHistVal[i];
                    TmpSpaceParams[i] = spaceParams[i];

                    TmpAccCalcTime[currentCarID][i] = accCalcTime[i];
                    TmpAccParams[currentCarID][i]= accParams[i];
                }

                for(int k=currentCarID+1;k<SendTo.size();k++){
                    acc_ahead = TmpAccHistVal[k-1];
                    speed_ahead = TmpVelHistVal[k-1];
                    timeDiff = simTime().dbl()-TmpAccCalcTime[currentCarID][k];

                    carSpeed = TmpVelHistVal[k] + (timeDiff*TmpAccHistVal[k]);
                    speed_ahead = speed_ahead+(acc_ahead*(simTime().dbl()-TmpAccCalcTime[currentCarID][k-1]));
                    carSpace = TmpSpaceParams[k] + ((speed_ahead-carSpeed)*timeDiff);

                    accAT=(alpha1*acc_ahead)+(alpha2*PL_Acc)+(alpha3*(carSpeed-speed_ahead))+(alpha4*(carSpeed-PL_Vel))+(alpha5*(platoon_gap-carSpace));

                    if(accAT>2.5) accAT = 2.5;//Ensure acceleration is not higher than max acceleration for vehicle type
                    if(accAT<-2.5) accAT = -2.5;//Ensure decceleration is not higher than max decceleration for vehicle type

                    TmpAccHistVal[k] = accAT;
                    TmpVelHistVal[k] = carSpeed;
                    TmpSpaceParams[k] = carSpace;
                    TmpAccCalcTime[currentCarID][k] = simTime().dbl();
                    TmpAccParams[currentCarID][k] = accAT;

                    if((simTime().dbl()-accCalcTime[k])>3){//Substitute old values if last node communication was too long ago
                        accHistVal[k]=accAT;
                        accCalcTime[k]=simTime().dbl();
                        velHistVal[k]=carSpeed;
                    }
                }
                if(!blnCoalese){
                    runAT = runAT + SimTime(0, SIMTIME_MS);
                    EV << simTime() << " MEController::handler om Car[" << currentCarID << "] URLLC delivery \n";
                }else{
                    runAT = runAT + SimTime(30, SIMTIME_MS);
                }
                ctrlData* ctrlD=new ctrlData("ctrlData");
                ctrlD->setCarID(currentCarID);ctrlD->setReadTime(carPack->getReadTime());
                scheduleAt(runAT, ctrlD);
                blnCoalese=true;

                cleanSendingMap(it);if(cPackQ.empty()) break;
            }
        }else if (!strcmp(msg->getName(), "initTraffic")){
            initTraffic();
        }else if(!strcmp(msg->getName(), "ctrlData")){
            ctrlData*  ctrlDatapack = check_and_cast<ctrlData*>(msg);
            sendControlPacket(ctrlDatapack->getCarID());
        }
    }else if (!strcmp(msg->getName(), "CarPack")){
        carPacket* carPktTmp = check_and_cast<carPacket*>(msg);
        if((simTime().dbl()-carPktTmp->getReadTime())<3){
            MEController::CarPacKey cpkt = {static_cast<int>(carPktTmp->getCarID()),carPktTmp->getReadTime()};
            cPackQ[cpkt] = carPktTmp;
            ControlData  = new cMessage("ControlData");
            EV << simTime() << " MEController::handler om carPktTmp.CarID = [" << carPktTmp->getCarID() << "] packetTime = [" << carPktTmp->getReadTime() << "] \n";
            EV << simTime() << " MEController::handler om cPackQ Size b4 Filter = [" << cPackQ.size() << "] \n";
            scheduleAt(simTime() + SimTime(50, SIMTIME_MS), ControlData);
        }
    }
}

void MEController::cleanSendingMap(std::map<MEController::CarPacKey,carPacket*>::iterator &IT){
    cPackQ.erase(IT);
}

void MEController::filterSendingMap(std::map<MEController::CarPacKey,carPacket*> &mMapper){
    //filter for latest entries only
    bool firstRun=false;
    std::list<CarPacKey> checkList;
    CarPacKey firstCar;
    for(std::map<MEController::CarPacKey,carPacket*>::iterator it=mMapper.begin(); it!=mMapper.end();++it){
        if(!firstRun){
            firstCar = it->first;
            firstRun=true;
            continue;
        }
        if(firstCar.Car_ID==it->first.Car_ID && firstCar.packTime<it->first.packTime){
            checkList.push_back(firstCar);
        }
        firstCar = it->first;
    }
    while(!checkList.empty()){
        mMapper.erase(mMapper.find(checkList.front()));
        checkList.pop_front();
    }
}

void MEController::sendControlPacket(int CarPos){
    controlPacket* packet;
    packet = new controlPacket("ctrlPack");
    packet->setCarID(CarPos);
    packet->setCtrlAcc(accParams[CarPos]);
    packet->setReadTime(accCalcTime[CarPos]);
    EV << simTime() << " MEController::sendControlPacket sending acceleration for Car[" << CarPos << "] @ "<< SendTo[CarPos] << "  value = " << accParams[CarPos] <<"\n";

    send(packet, "mePlatformOut");
    //socket.sendTo(packet, SendTo[CarPos], destPort_);
    packet = nullptr;

    //cascade to followers
    for(int j=CarPos+1;j<SendTo.size();j++){
        packet = new controlPacket("ctrlPack");
        packet->setCarID(j);
        packet->setCtrlAcc(TmpAccParams[CarPos][j]);
        packet->setReadTime(TmpAccCalcTime[CarPos][j]);
        EV << simTime() << " MEController::sendControlPacket Cascading to Car[" << j << "] @ "<< SendTo[j] << "  value = " << TmpAccParams[CarPos][j] <<"\n";
        //socket.sendTo(packet, SendTo[j], destPort_);
        packet = nullptr;
    }
    //**/
}
