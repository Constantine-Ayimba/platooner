//
//                           SimuLTE
//
// This file is part of a software released under the license included in file
// "license.pdf". This license can be also found at http://www.ltesimulator.com/
// The above file and the present reference are part of the software itself,
// and cannot be removed from it.
//


#include <cmath>
#include <string.h>
#include <algorithm>
#include <iostream>
#include <list>
#include "ControllerService.h"
#include "apps/mec/MEController/startUp_m.h"

#include <chrono>
#include <thread>
#include <sstream>
#include <fstream>

Define_Module(ControllerService);

std::map<ControllerService::CarPacKey,UEcarPacket*> ControllerService::cPackQ;

double ControllerService::TmpAccCalcTime[num_vehicles][num_vehicles];
double ControllerService::TmpAccParams[num_vehicles][num_vehicles];

double ControllerService::accParams[num_vehicles];
double ControllerService::speedParams[num_vehicles];
double ControllerService::spaceParams[num_vehicles];


std::vector<inet::L3Address> ControllerService::SendTo;
std::vector<inet::L3Address> ControllerService::SendFrom;


double ControllerService::velHistTime[num_vehicles];
double ControllerService::velHistVal[num_vehicles];
double ControllerService::pktReceived[num_vehicles];
long ControllerService::lastPacketID[num_vehicles];
double ControllerService::accHistVal[num_vehicles];
double ControllerService::accCalcTime[num_vehicles];

double ControllerService::PL_Acc;
double ControllerService::PL_Vel;

void ControllerService::initialize(int stage)
{
    EV << "ControllerService::initialize: stage " << stage << endl;

    cSimpleModule::initialize(stage);

    if (stage != inet::INITSTAGE_APPLICATION_LAYER)
        return;
    // setting ControllerService gate sizes
    platoonLog_=par("platoonLogFile").stringValue();
    int maxMEApps = 0;
    cModule* mePlatform = getParentModule();

    c1=par("c1").doubleValue();
    eta=par("eta").doubleValue();
    omega=par("omega").doubleValue();
    lambda=par("lambda").doubleValue();
    head_Time=par("head_Time").doubleValue();
    platoon_gap=par("platoon_gap").doubleValue();
    wanted_Speed=par("wanted_Speed").doubleValue();


    pastHost_ = inet::L3AddressResolver().resolve((char*)"0.0.0.0");

    if(mePlatform != NULL){
        cModule* meHost = mePlatform->getParentModule();
        if(meHost->hasPar("maxMEApps"))
            maxMEApps = meHost->par("maxMEApps").longValue();
        else
            throw cRuntimeError("ControllerService::initialize - \tFATAL! Error when getting meHost.maxMEApps parameter!");

        this->setGateSize("meAppOut", maxMEApps);
        this->setGateSize("meAppIn", maxMEApps);
    }else{
        EV << "ControllerService::initialize - ERROR getting mePlatform cModule!" << endl;
        throw cRuntimeError("ControllerService::initialize - \tFATAL! Error when getting getParentModule()");
    }
}

void ControllerService::handleMessage(cMessage *msg){
    EV << "ControllerService::handleMessage - \n";
    if (msg->isSelfMessage()){
        if (!strcmp(msg->getName(), "ControlData") && cPackQ.size()>0){
            double now_U;
            double alpha1 = 1.00 - c1;
            double alpha2 = c1;
            double alpha5 = -(omega*omega);
            double alpha4 = -(c1*omega*(eta + sqrt(eta*eta-1)));
            double alpha3 = -((2*eta-(c1*(eta + sqrt(eta*eta-1))))*omega);

            int breakAT;bool blnCoalese=true;int currentCarID;int waitCounter=0;
            double carSpace;double carSpeed;SimTime runAT = simTime();std::string strRead="";double TransAvg=0;int avgCount=1;
            std::list< std::map<CarPacKey,UEcarPacket*>::iterator> iteratorList;

            filterSendingMap(cPackQ);

            EV << simTime() << " MEControllerApp::handler om cPackQ Size after Filter = [" << cPackQ.size() << "] \n";

            for(std::map<ControllerService::CarPacKey,UEcarPacket*>::iterator it=cPackQ.begin(); it!=cPackQ.end();++it){
                double TmpAccHistVal[num_vehicles];
                double TmpVelHistVal[num_vehicles];
                double TmpSpaceParams[num_vehicles];

                double acc_ahead = 0.00;double speed_ahead = 0.00;double timeDiff = 0.00;double accAT;
                UEcarPacket* carPack = it->second;

                currentCarID = carPack->getCarID();
                strRead=strRead+std::to_string(currentCarID)+";";

                EV << simTime() << " MEControllerApp::handler om: Car with IP: " << destAddress_.str() << " , packet-@ - " << carPack->getReadTime() << " , currentCarID - " << currentCarID << endl;

                carSpace = carPack->getHowFar();
                carSpeed = carPack->getCarSpeed();


                if((int)carPack->getRelVel()==0 && (int)carSpace==-1){
                    now_U = wanted_Speed;
                    PL_Vel = carSpeed;
                    PL_Acc = carPack->getCarAcc();
                }else{
                    if((simTime().dbl()-carPack->getReadTime())>3.0){ //Age of Information too old, don't use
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
                    if(now_U<-9.0) now_U = -9.0;//Ensure decceleration is not higher than max decceleration for vehicle type
                }

                accHistVal[currentCarID] = carPack->getCarAcc();//(carSpeed-velHistVal[carID])/(carPack->getReadTime()-(velHistTime[carID]));//carPack->getCarAcc();
                velHistTime[currentCarID] = carPack->getReadTime();

                velHistVal[currentCarID] = carSpeed;
                spaceParams[currentCarID] = carSpace;
                accCalcTime[currentCarID] = simTime().dbl();
                accParams[currentCarID]= now_U;

                EV << simTime() << " MEControllerApp::handler om Car[" << currentCarID << "] @ simTime = " << carPack->getReadTime() << "\n";
                EV << simTime() << " MEControllerApp::handler om Car[" << currentCarID << "] acc_ahead = " << acc_ahead << ", speed_ahead = " << speed_ahead << ", carSpeed = " << carSpeed << ", PL_Vel = " << PL_Vel << ", carSpace = " << carSpace <<"\n";
                EV << simTime() << " MEControllerApp::handler om Car[" << currentCarID << "] Now_U = " << now_U << "\n";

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
                    if(accAT<-9.0) accAT = -9.0;//Ensure decceleration is not higher than max decceleration for vehicle type

                    TmpAccHistVal[k] = accAT;
                    TmpVelHistVal[k] = carSpeed;
                    TmpSpaceParams[k] = carSpace;
                    TmpAccCalcTime[currentCarID][k] = simTime().dbl();
                    TmpAccParams[currentCarID][k] = accAT;

                    if((simTime().dbl()-accCalcTime[k])>3.0){//Substitute old values if last node communication was too long ago
                        accHistVal[k]=accAT;
                        accCalcTime[k]=simTime().dbl();
                        velHistVal[k]=carSpeed;
                    }
                }
                if(!blnCoalese){
                    runAT = runAT + SimTime(0, SIMTIME_MS);
                    EV << simTime() << " MEControllerApp::handler om Car[" << currentCarID << "] URLLC delivery \n";
                }else{
                    runAT = runAT + SimTime(10, SIMTIME_MS);
                }
                Serv_ctrlData* ctrlD=new Serv_ctrlData("ctrlData");
                ctrlD->setCarID(currentCarID);ctrlD->setReadTime(carPack->getReadTime());
                ctrlD->setArrivalGate(carPack->getArrivalGate()->getIndex());
                scheduleAt(runAT, ctrlD);
                blnCoalese=true;

                cleanSendingMap(it);if(cPackQ.empty()) break;
            }
        }else if(!strcmp(msg->getName(), "ctrlData")){
            Serv_ctrlData*  ctrlDatapack = check_and_cast<Serv_ctrlData*>(msg);
            EV << simTime() << " MEControllerApp::handler Planning to send to Car[" << ctrlDatapack->getCarID() << "] \n";
            sendControlPacket(ctrlDatapack->getCarID(),ctrlDatapack->getArrivalGate());
        }
    }else if(!strcmp(msg->getName(), "startUp")){
        startUp* pkt = check_and_cast<startUp*>(msg);

        inet::L3Address carAddress = inet::L3AddressResolver().resolve(pkt->getUeSimbolicAddress());

        std::vector<inet::L3Address>::iterator it = std::find(SendTo.begin(), SendTo.end(), carAddress);

        if(it != SendTo.end()){
            int idxSend = std::distance(SendTo.begin(), it);
            EV << "ControllerService::handleMessage - UE address " << pkt->getUeSimbolicAddress() << " Entry found" << endl;
            EV << "ControllerService::handleMessage - Replacing MEC Host " << SendFrom.at(idxSend) << " with " << pkt->getMeHostSimbolicAddress() << endl;
            SendFrom.at(idxSend) = inet::L3AddressResolver().resolve(pkt->getMeHostSimbolicAddress());
            std::string strShowAll="";
            for(int j=0;j<SendTo.size();j++){
                strShowAll+=SendTo.at(j).str() + "\t" + SendFrom.at(j).str() + "\n";
            }
            EV << "ControllerService::Changement - ShowVector \n" << strShowAll << endl;
        }else{
            EV << "ControllerService::StartUp - init Static Vectors SendTo [" << SendTo.size() << "]" << endl;
            SendTo.push_back(carAddress);
            SendFrom.push_back(inet::L3AddressResolver().resolve(pkt->getMeHostSimbolicAddress()));
        }

        delete msg;
    }else if(!strcmp(msg->getName(), "shutDown")){
        startUp* pkt = check_and_cast<startUp*>(msg);
        EV << "ControllerService::shutDown - for " << pkt->getUeSimbolicAddress() << endl;

        pastHost_ = inet::L3AddressResolver().resolve(pkt->getMeHostSimbolicAddress());
        delete pkt;
    }else if (!strcmp(msg->getName(), "CarPack")){
        UEcarPacket* carPktTmp = check_and_cast<UEcarPacket*>(msg);
        EV << "MEControllerApp::handleMessage - for Car[" << carPktTmp->getCarID() << "] Frame-ID = " << carPktTmp->getIDframe() << " @ " << simTime().dbl() << endl;
        if((simTime().dbl()-carPktTmp->getReadTime())<3){
            ControllerService::CarPacKey cpkt = {static_cast<int>(carPktTmp->getCarID()),carPktTmp->getReadTime()};
            lastPacketID[carPktTmp->getCarID()] = carPktTmp->getIDframe();
            pktReceived[carPktTmp->getCarID()] = simTime().dbl();
            cPackQ[cpkt] = carPktTmp;

            /************************* CAT's MEAO ***********************/

            if(strlen(platoonLog_)>0){
                std::stringstream ss;
                ss << carPktTmp->getReadTime() << "\t" << carPktTmp->getSourceAddress() << "\t" << carPktTmp->getDestinationAddress() << "\t" << carPktTmp->getCarSpeed() << "\t" << carPktTmp->getHowFar();
                writeLog(ss.str());
            }

             /***********************************************************/

            ControlData  = new cMessage("ControlData");
            EV << simTime() << " ControllerService::handleMessage carPktTmp.CarID = [" << carPktTmp->getCarID() << "] packetTime = [" << carPktTmp->getReadTime() << "] \n";
            EV << simTime() << " ControllerService::handleMessage cPackQ Size b4 Filter = [" << cPackQ.size() << "] \n";
            scheduleAt(simTime() + SimTime(10, SIMTIME_MS), ControlData);
        }
    }else{
        MEcontrolPacket* packet = check_and_cast<MEcontrolPacket*>(msg);
        if (packet == 0){
            throw cRuntimeError("ControllerService::handleMessage - \tFATAL! Error when casting to MEcontrolPacket");
        }else{
            EV << "ControllerService::handleMessage - Received " << packet->getType() << " type ControllerService from " << packet->getSourceAddress() << "\n";
            packet->setType(INFO_MEAPP);
            try{
                send(packet, "meAppOut", packet->getArrivalGate()->getIndex());
            }catch(...){
                return;
            }
            packet=nullptr;
        }
    }
}
void ControllerService::writeLog(const std::string strLog){
    char filename[strlen(platoonLog_)];
    strcpy(filename, platoonLog_);
    std::fstream appendFileToWorkWith;
    appendFileToWorkWith.open(filename, std::fstream::in | std::fstream::out | std::fstream::app);

    // If file does not exist, Create new file
    if(!appendFileToWorkWith){
        appendFileToWorkWith.open(filename,  std::fstream::in | std::fstream::out | std::fstream::trunc);
        appendFileToWorkWith << simTime() << "\t" << strLog << "\n";
        appendFileToWorkWith.close();
    }else{
        appendFileToWorkWith << simTime() << "\t" << strLog << "\n";
        appendFileToWorkWith.close();
    }
    return;
}
void ControllerService::cleanSendingMap(std::map<ControllerService::CarPacKey,UEcarPacket*>::iterator &IT){
    cPackQ.erase(IT);
}
void ControllerService::filterSendingMap(std::map<ControllerService::CarPacKey,UEcarPacket*> &mMapper){
    //filter for latest entries only
    bool firstRun=false;
    std::list<CarPacKey> checkList;
    CarPacKey firstCar;
    for(std::map<ControllerService::CarPacKey,UEcarPacket*>::iterator it=mMapper.begin(); it!=mMapper.end();++it){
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

void ControllerService::sendControlPacket(int CarPos,int sendIndex){
    if(!(gate("meAppOut", sendIndex)->isConnected())){
        EV << simTime() << " ControllerService::sendControlPacket meAppOut gate is not connected, control packet not sent." << endl;
        return;
    }
    MEcontrolPacket* packet;
    packet = new MEcontrolPacket("ctrlPack");

    packet->setSourceAddress(SendFrom[CarPos].str().c_str());
    packet->setDestinationAddress(SendTo[CarPos].str().c_str());
    EV << simTime() << " ControllerService::sendControlPacket sending to " << SendTo[CarPos].str().c_str() << endl;
    packet->setType(INFO_MEAPP);
    packet->setCarID(CarPos);
    packet->setCtrlAcc(accParams[CarPos]);
    packet->setReadTime(pktReceived[CarPos]);
    packet->setFrameID(lastPacketID[CarPos]);
    EV << simTime() << " ControllerService::sendControlPacket sending acceleration for Car[" << CarPos << "] @ "<< SendTo[CarPos] << "  value = " << accParams[CarPos] <<"\n";

    try{
        send(packet, "meAppOut", sendIndex);
    }catch(...){
        return;
    }
    packet = nullptr;

    //cascade to followers

    for(int j=CarPos+1;j<SendTo.size();j++){
        packet = new MEcontrolPacket("ctrlPack");

        packet->setCarID(j);
        packet->setSourceAddress(SendFrom[j].str().c_str());
        packet->setDestinationAddress(SendTo[j].str().c_str());
        packet->setCtrlAcc(TmpAccParams[CarPos][j]);
        packet->setReadTime(0);
        packet->setFrameID(-1);
        //packet->setMEModuleName("MEControllerApp");
        //packet->setRequiredService("ControllerService");
        packet->setType(INFO_MEAPP);
        EV << simTime() << " ControllerService::sendControlPacket Cascading to Car[" << j << "] @ "<< SendTo[j] << "  value = " << TmpAccParams[CarPos][j] <<"\n";
        try{
            if(!(gate("meAppOut", sendIndex)->isConnected())){
                send(packet, "meAppOut", sendIndex);
            }
        }catch(...){

        }
        packet = nullptr;
    }
    //**/
}

