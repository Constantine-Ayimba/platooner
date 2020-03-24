//
//                           SimuLTE
//
// This file is part of a software released under the license included in file
// "license.pdf". This license can be also found at http://www.ltesimulator.com/
// The above file and the present reference are part of the software itself,
// and cannot be removed from it.
//

#include <cmath>
#include "apps/platooner/Controller.h"
#include <string.h>
#include <list>


#define round(x) floor((x) + 0.5)

Define_Module(Controller);

SimTime Controller::packetQueueTime;
std::map<Controller::CarPacKey,carPacket*> Controller::cPackQ;

double Controller::TmpAccCalcTime[10][10];
double Controller::TmpAccParams[10][10];

double Controller::accParams[10];

double Controller::speedParams[10];
double Controller::spaceParams[10];

double Controller::maxAcc=0;


std::vector<inet::L3Address> Controller::SendTo;


double Controller::velHistTime[10];
double Controller::velHistVal[10];

double Controller::accHistVal[10];
double Controller::accCalcTime[10];

double Controller::PL_Acc;
double Controller::PL_Vel;

double Controller::c1 = 0.5;
double Controller::eta = 1.0;//damping ratio
double Controller::omega = 0.2;//controller bandwidth
double Controller::platoon_gap = 5.0;
double Controller::head_Time = 1.5;
double Controller::lambda = 0.1;
double Controller::wanted_Speed[5];

Controller::Controller(){
    ControlData = nullptr;
    stopSimulation = nullptr;
}

Controller::~Controller(){
    cancelAndDelete(ControlData);
    cancelAndDelete(stopSimulation);
}

void Controller::initialize(int stage)
{
    EV << "Controller::initialize: stage " << stage << endl;

    cSimpleModule::initialize(stage);

    if (stage != inet::INITSTAGE_APPLICATION_LAYER)
        return;
    wanted_Speed[0]=30;
    wanted_Speed[1]=30;
    wanted_Speed[2]=30;
    wanted_Speed[3]=30;
    wanted_Speed[4]=30;


    localPort_ = par("localPort");
    destPort_ = par("destPort");

    initTraffic_ = new cMessage("initTraffic");
    initTraffic();
    packetQueueTime=NULL;
}

void Controller::initTraffic(){
    std::string destAddress = par("destAddress").stringValue();
    cModule* destModule = getModuleByPath(par("destAddress").stringValue());
    if (destModule == NULL){
        // this might happen when users are created dynamically
        EV << simTime() << " Controller::initTraffic - destination " << destAddress << " not found" << endl;

        simtime_t offset = 0.01; // TODO check value
        scheduleAt(simTime() + SimTime(100, SIMTIME_MS), initTraffic_);
        EV << simTime() << " Controller::initTraffic - the node will retry to initialize traffic in " << offset << " seconds " << endl;
    }else{
        delete initTraffic_;

        destAddress_ = inet::L3AddressResolver().resolve(par("destAddress").stringValue());
        SendTo.push_back(inet::L3AddressResolver().resolve(par("destAddress").stringValue()));
        socket.setOutputGate(gate("udpOut"));
        socket.bind(localPort_);

        EV << simTime() << " Controller::initTraffic - binding to port: local:" << localPort_ << " , dest: " << destAddress_.str() << ":" << destPort_ << endl;
        selfSource_ = new cMessage("AllByMyself");
        scheduleAt(simTime() + SimTime(100, SIMTIME_MS), selfSource_);
    }
}

void Controller::handleMessage(cMessage *msg){
    double now_U;
    double alpha1 = 1.00 - c1;
    double alpha2 = c1;
    double alpha5 = -(omega*omega);
    double alpha4 = -(c1*omega*(eta + sqrt(eta*eta-1)));
    double alpha3 = -((2*eta-(c1*(eta + sqrt(eta*eta-1))))*omega);

    if (msg->isSelfMessage()){
        if (!strcmp(msg->getName(), "ControlData")){
            int breakAT;bool blnCoalese=true;int currentCarID;int waitCounter=0;
            double carSpace;double carSpeed;SimTime runAT = simTime();std::string strRead="";double TransAvg=0;int avgCount=1;
            std::list< std::map<CarPacKey,carPacket*>::iterator> iteratorList;

            //filter for latest entries only
            bool firstRun=false;
            std::list<CarPacKey> checkList;
            CarPacKey firstCar;
            for(std::map<Controller::CarPacKey,carPacket*>::iterator it=cPackQ.begin(); it!=cPackQ.end();++it){
                if(!firstRun){
                    firstCar = it->first;
                    firstRun=true;
                    continue;
                }
                if(firstCar.Car_ID==it->first.Car_ID){
                    checkList.push_back(firstCar);
                }
                firstCar = it->first;
            }
            while(!checkList.empty()){
                cPackQ.erase (cPackQ.find(checkList.front()));
                checkList.pop_front();
            }


            for(std::map<Controller::CarPacKey,carPacket*>::iterator it=cPackQ.begin(); it!=cPackQ.end();++it){
                double TmpAccHistVal[10];
                double TmpVelHistVal[10];
                double TmpSpaceParams[10];
                double acc_ahead = 0.00;double speed_ahead = 0.00;double timeDiff = 0.00;double accAT;
                carPacket* carPack = it->second;

                currentCarID = carPack->getCarID();
                strRead=strRead+std::to_string(currentCarID)+";";

                EV << simTime() << " Controller::handler om: Car with IP: " << destAddress_.str() << " , packet-@ - " << carPack->getReadTime() << " , currentCarID - " << currentCarID << endl;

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
                    acc_ahead = accHistVal[currentCarID-1];
                    speed_ahead = velHistVal[currentCarID-1];

                    timeDiff = simTime().dbl()-carPack->getReadTime();
                    if(timeDiff>0.00){
                        carSpeed = carSpeed + (timeDiff*carPack->getCarAcc());
                        speed_ahead = speed_ahead+(acc_ahead*(simTime().dbl()-accCalcTime[currentCarID-1]));
                        carSpace = carSpace + ((speed_ahead-carSpeed)*timeDiff);
                    }

                    now_U = (alpha1*acc_ahead)+(alpha2*PL_Acc)+(alpha3*(carSpeed-speed_ahead))+(alpha4*(carSpeed-PL_Vel))+(alpha5*(platoon_gap-carSpace));

                    //if(carSpace<(platoon_gap) && (carSpeed-speed_ahead)>0 && now_U>0){

                    TransAvg=(TransAvg+(simTime().dbl()-carPack->getReadTime()))/avgCount;avgCount++;
                    if((((carSpeed-speed_ahead)*TransAvg)*2 > (carSpace*0.5)) || (simTime().dbl()-carPack->getReadTime() > 0.3)){
                        blnCoalese = false;
                    }

                }

                accHistVal[currentCarID] = carPack->getCarAcc();//(carSpeed-velHistVal[carID])/(carPack->getReadTime()-(velHistTime[carID]));//carPack->getCarAcc();
                velHistTime[currentCarID] = carPack->getReadTime();
                velHistVal[currentCarID] = carSpeed;
                spaceParams[currentCarID] = carSpace;
                accCalcTime[currentCarID] = simTime().dbl();
                accParams[currentCarID]= now_U;

                EV << simTime() << " Controller::handler om Car[" << currentCarID << "] @ simTime = " << carPack->getReadTime() << "\n";
                EV << simTime() << " Controller::handler om Car[" << currentCarID << "] acc_ahead = " << acc_ahead << ", speed_ahead = " << speed_ahead << ", carSpeed = " << carSpeed << ", PL_Vel = " << PL_Vel << ", carSpace = " << carSpace <<"\n";
                EV << simTime() << " Controller::handler om Car[" << currentCarID << "] Now_U = " << now_U << "\n";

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

                    TmpAccHistVal[k] = accAT;
                    TmpVelHistVal[k] = carSpeed;
                    TmpSpaceParams[k] = carSpace;
                    TmpAccCalcTime[currentCarID][k] = simTime().dbl();
                    TmpAccParams[currentCarID][k] = accAT;
                }

                iteratorList.push_back(it);

                //cPackQ.erase(cPackQ.find(Controller::CarPacKey(carPack->getCarID(),carPack->getReadTime())));
                //vary the time lag from +100 to smaller for uRLLC type communication

                if(!blnCoalese){
                    runAT = runAT + SimTime(0, SIMTIME_MS);
                    EV << simTime() << " Controller::handler om Car[" << currentCarID << "] URLLC delivery \n";
                }else{
                    runAT = runAT + SimTime(30, SIMTIME_MS);
                }
                ctrlData* ctrlD=new ctrlData("ctrlData");
                ctrlD->setCarID(currentCarID);ctrlD->setReadTime(carPack->getReadTime());
                scheduleAt(runAT, ctrlD);
                blnCoalese=true;
            }
            while(!iteratorList.empty()){
                cPackQ.erase(iteratorList.front());iteratorList.pop_front();
            }
        }else if (!strcmp(msg->getName(), "initTraffic")){
            initTraffic();
        }else if(!strcmp(msg->getName(), "ctrlData")){
            ctrlData*  ctrlDatapack = check_and_cast<ctrlData*>(msg);
            sendControlPacket(ctrlDatapack->getCarID());
        }
    }else if (!strcmp(msg->getName(), "CarPack")){
        carPacket* carPktTmp = check_and_cast<carPacket*>(msg);
        Controller::CarPacKey cpkt = {static_cast<int>(carPktTmp->getCarID()),carPktTmp->getReadTime()};
        cPackQ[cpkt] = carPktTmp;
        ControlData  = new cMessage("ControlData");
        EV << simTime() << " Controller::handler om cPackQ Size = [" << cPackQ.size() << "] ";
        scheduleAt(simTime() + SimTime(100, SIMTIME_MS), ControlData);
    }
}


void Controller::sendControlPacket(int CarPos){
    controlPacket* packet;
    packet = new controlPacket("ctrlPack");
    packet->setCarID(CarPos);
    packet->setCtrlAcc(accParams[CarPos]);
    packet->setReadTime(accCalcTime[CarPos]);
    EV << simTime() << " Controller::sendControlPacket sending acceleration for Car[" << CarPos << "] @ "<< SendTo[CarPos] << "  value = " << accParams[CarPos] <<"\n";
    socket.sendTo(packet, SendTo[CarPos], destPort_);
    packet = nullptr;

    //cascade to followers

    for(int j=CarPos+1;j<SendTo.size();j++){
        packet = new controlPacket("ctrlPack");
        packet->setCarID(j);
        packet->setCtrlAcc(TmpAccParams[CarPos][j]);
        packet->setReadTime(TmpAccCalcTime[CarPos][j]);
        EV << simTime() << " Controller::sendControlPacket Cascading to Car[" << j << "] @ "<< SendTo[j] << "  value = " << TmpAccParams[CarPos][j] <<"\n";
        socket.sendTo(packet, SendTo[j], destPort_);
        packet = nullptr;
    }
    //**/
}
