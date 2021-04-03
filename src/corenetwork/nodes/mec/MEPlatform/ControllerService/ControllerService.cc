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
std::map<ControllerService::CarPacKey,simtime_t> ControllerService::arrivedAt;
std::map<int,std::map<int,double>> ControllerService::MapTmpAccCalcTime;

std::map<int,double> ControllerService::MapTmpCreatedTime;

bool ControllerService::blnFirstRun=false;

int ControllerService::SafetyCarIndex=0;
int ControllerService::varSpeedCounter=0;

int ControllerService::carSpaceCount=0;
int ControllerService::carLowCount=0;
int ControllerService::carLeast=0;
double ControllerService::carSpaceMean=0.0;
double ControllerService::SpaceForceMean=0.0;
double ControllerService::carSquare=0.0;
double ControllerService::platoon_gap=5.0;
double ControllerService::wanted_Speed=5.0;

std::map<int,std::map<int,double>> ControllerService::MapTmpAccParams;
std::map<int,double> ControllerService::MapaccParams;
std::map<int,double> ControllerService::MapspaceParams;
std::vector<inet::L3Address> ControllerService::SendTo;
std::vector<inet::L3Address> ControllerService::SendFrom;
std::map<int,double> ControllerService::MapvelHistTime;
std::map<int,double> ControllerService::MapvelHistVal;
std::map<int,double> ControllerService::MappktReceived;
std::map<int,long> ControllerService::MaplastPacketID;
std::map<int,double> ControllerService::MapaccHistVal;
std::map<int,double> ControllerService::MapaccCalcTime;

std::map<int,double> ControllerService::MapaccAheadEstimate;
std::map<int,double> ControllerService::MapaccAheadEstimateTime;
std::map<int,double> ControllerService::MapspeedAheadEstimate;
std::map<int,bool> ControllerService::MapSkipMe;


double ControllerService::PL_Acc;
double ControllerService::PL_Vel;
double ControllerService::sumRTT_=0.0;
int ControllerService::RTT_counter_=0;

void ControllerService::initialize(int stage)
{
    EV << "ControllerService::initialize: stage " << stage << endl;

    cSimpleModule::initialize(stage);

    if (stage != inet::INITSTAGE_APPLICATION_LAYER)
        return;

    initContext();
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

    LeadSpeed_ = registerSignal("LeadSpeed");
    FFSpeed_ = registerSignal("FFSpeed");
    FourSpeed_ = registerSignal("FourSpeed");
    SixSpeed_ = registerSignal("SixSpeed");
    MidSpeed_ = registerSignal("MidSpeed");


    eRTT_ = registerSignal("eRTT");
    LeadAcc_ = registerSignal("LeadAcc");
    spaceForce_ = registerSignal("spaceForce");
    spaceMean_ = registerSignal("spaceMean");
    FFSpace_ = registerSignal("FFSpace");
    MidSpace_= registerSignal("MidSpace");
    FourSpace_ = registerSignal("FourSpace");
    SixSpace_ = registerSignal("SixSpace");
    CtrlTime_ = registerSignal("CtrlTime");

    if(mePlatform != NULL){
        cModule* meHost = mePlatform->getParentModule();
        if(meHost->hasPar("maxMEApps"))
            maxMEApps = meHost->par("maxMEApps").intValue();
        else
            throw cRuntimeError("ControllerService::initialize - \tFATAL! Error when getting meHost.maxMEApps parameter!");

        this->setGateSize("meAppOut", maxMEApps);
        this->setGateSize("meAppIn", maxMEApps);
    }else{
        EV << "ControllerService::initialize - ERROR getting mePlatform cModule!" << endl;
        throw cRuntimeError("ControllerService::initialize - \tFATAL! Error when getting getParentModule()");
    }

}
void ControllerService::initContext(){
    if(!blnFirstRun){
        blnFirstRun=true;
        for(int i=0;i<par("num_vehicles").intValue();i++){
            MapaccParams[i]=0.0;
            MapspaceParams[i]=0.0;
            MapvelHistTime[i]=0.0;
            MapvelHistVal[i]=0.0;
            MappktReceived[i]=0.0;
            MaplastPacketID[i]=-1;
            MapaccHistVal[i]=0.0;
            MapaccCalcTime[i]=0.0;
            MapTmpCreatedTime[i]=0.0;
            MapSkipMe[i]=false;
            for(int j=0;j<par("num_vehicles").intValue();j++){
                MapTmpAccCalcTime[i][j]=0.0;
                MapTmpAccParams[i][j]=0.0;
            }
        }
    }
}
void ControllerService::handleMessage(cMessage *msg){
    EV << "ControllerService::handleMessage - \n";
    if (msg->isSelfMessage()){
        if (!strcmp(msg->getName(), "ControlData") && cPackQ.size()>0){
            EV << "ControllerService::handleMessage calling handleControlDirectives" << endl;//integrate source feed to Queue
            handleControlDirectives(msg);
            //implement queue out
        }else if(!strcmp(msg->getName(), "ctrlData")){
            Serv_ctrlData*  ctrlDatapack = check_and_cast<Serv_ctrlData*>(msg);
            EV << simTime() << " ControllerService::handler Planning to send to Car[" << ctrlDatapack->getCarID() << "] \n";
            sendControlPacket(ctrlDatapack->getCarID(),ctrlDatapack->getArrivalGate());
        }
    }else if(!strcmp(msg->getName(), "startUp")){
        handleStartService(msg);
    }else if(!strcmp(msg->getName(), "shutDown")){
        startUp* pkt = check_and_cast<startUp*>(msg);
        EV << "ControllerService::shutDown - for " << pkt->getUeSimbolicAddress() << endl;
        pastHost_ = inet::L3AddressResolver().resolve(pkt->getMeHostSimbolicAddress());
        delete pkt;
    }else if (!strcmp(msg->getName(), "CarPack")){
        handleIncomingReport(msg);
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

void ControllerService::handleIncomingReport(cMessage *msg){
    UEcarPacket* carPktTmp = check_and_cast<UEcarPacket*>(msg);
    if(carPktTmp->getIDframe()>MaplastPacketID[carPktTmp->getCarID()]){
        if(carPktTmp->getExpedite()){
            //handleEmergencyDirective(msg);
            //return;
        }
        EV << "ControllerService::handleIncomingReport - for Car[" << carPktTmp->getCarID() << "] Frame-ID = " << carPktTmp->getIDframe() << " @ " << simTime().dbl() << endl;
        ControllerService::CarPacKey cpkt = {static_cast<int>(carPktTmp->getCarID()),carPktTmp->getReadTime()};
        MaplastPacketID[carPktTmp->getCarID()] = carPktTmp->getIDframe();
        MappktReceived[carPktTmp->getCarID()] = simTime().dbl();
        cPackQ[cpkt] = carPktTmp;
        arrivedAt[cpkt] = simTime();
        ControlData  = new cMessage("ControlData");
        EV << simTime() << " ControllerService::handleIncomingReport carPktTmp.CarID = [" << carPktTmp->getCarID() << "] packetTime = [" << carPktTmp->getReadTime() << "] \n";
        EV << simTime() << " ControllerService::handleIncomingReport cPackQ Size b4 Filter = [" << cPackQ.size() << "] \n";
        if(!ControlData->isScheduled()){
            scheduleAt(simTime() + SimTime(30, SIMTIME_MS), ControlData); // WAIT long enough for most if not ALL reports to come in
        }
    }
}
void ControllerService::handleEmergencyDirective(cMessage *msg){

    double acc_ahead = 0.00;double speed_ahead = 0.00;double timeDiff = 0.00;double accAT;double speed_ahead_1=0.0;
    double dist_ahead=0.0;double dist_moved=0.0;double dist_moved_1=0.0;

    bool blnCoalese=true;int currentCarID;
    double carSpace;double carSpeed;simtime_t runAT = simTime();double TransAvg=0;char * strDelivery;
    double now_U,alpha1,alpha2,alpha5,alpha4,alpha3;

    UEcarPacket* carPack = check_and_cast<UEcarPacket*>(msg);
    currentCarID = carPack->getCarID();

    if(currentCarID==1){
        acc_ahead = MapaccHistVal[currentCarID-1]; // Platoon leader, use actual acceleration
    }else{
        acc_ahead = MapaccParams[currentCarID-1]; // Use controller assigned acceleration
    }

    carSpace = carPack->getHowFar();
    carSpeed = carPack->getCarSpeed();
    int lastGateIndex=carPack->getArrivalGate()->getIndex();
    MaplastPacketID[currentCarID]=carPack->getIDframe();
    MapTmpCreatedTime[currentCarID]=carPack->getReadTime();

    speed_ahead = MapvelHistVal[currentCarID-1];

    timeDiff = simTime().dbl()-carPack->getReadTime();
    carSpeed = carSpeed + (timeDiff*carPack->getCarAcc());
    speed_ahead_1 = (carPack->getRelVel()+carPack->getCarSpeed());
    speed_ahead = speed_ahead+(acc_ahead*(simTime().dbl()-MapaccCalcTime[currentCarID-1]));

    dist_ahead= ((speed_ahead_1+speed_ahead)/2)*timeDiff; // trapezoidal area, integration of speed with time to get distance
    carSpace = carSpace+dist_ahead;
    carSpace = carSpace-(((carSpeed+carPack->getCarSpeed())/2)*timeDiff);// initial spacing from radar less trapezoidal area, distance traveled since measurement was made

    now_U = (alpha1*acc_ahead)+(alpha2*PL_Acc)+(alpha3*(carSpeed-speed_ahead))+(alpha4*(carSpeed-PL_Vel))+(alpha5*(platoon_gap-carSpace));
    if(now_U>par("maxAcceleration").doubleValue()){ //Ensure acceleration is not higher than max acceleration for vehicle type
        now_U = par("maxAcceleration").doubleValue();
    }else if(now_U < (0-(par("maxDecceleration").doubleValue()))){ //Ensure deceleration is not higher than max deceleration for vehicle type
        now_U = 0-par("maxDecceleration").doubleValue();
    }

    if(currentCarID>0) MapaccHistVal[currentCarID] = now_U; //Keep old acceleration in case of platoon leader
    MapvelHistTime[currentCarID] = simTime().dbl();

    MapvelHistVal[currentCarID] = carSpeed;
    MapspaceParams[currentCarID] = carSpace;
    MapaccCalcTime[currentCarID] = simTime().dbl();
    MapaccParams[currentCarID]= now_U;

    EV << simTime() << " ControllerService::handleEmergencyDirective Car[" << currentCarID << "] @ simTime = " << MapvelHistTime[currentCarID] << "\n";
    EV << simTime() << " ControllerService::handleEmergencyDirective Car[" << currentCarID << "] acc_ahead = " << acc_ahead << ", speed_ahead = " << speed_ahead << ", carSpeed = " << carSpeed << ", PL_Vel = " << PL_Vel << ", carSpace = " << carSpace <<"\n";
    EV << simTime() << " ControllerService::handleEmergencyDirective Car[" << currentCarID << "] Now_U = " << now_U << "\n";

    strDelivery=(char*)"1";
    EV << simTime() << " ControllerService::handleEmergencyDirective Car[" << currentCarID << "] URLLC delivery \n";

    //************************* CAT's MEAO ***********************/
    EV << "ControllerService::handleEmergencyDirective platoonLog_ File = " << platoonLog_ << endl;
    if(strlen(platoonLog_)>0){
        std::stringstream ss;
        try{
            ss << simTime().dbl() << "\t" << carPack->getReadTime() << "\t" << inet::L3AddressResolver().resolve(carPack->getSourceAddress()) << "\t" << inet::L3AddressResolver().resolve(carPack->getDestinationAddress()) << "\t" << carPack->getCarSpeed() << "\t" << carPack->getCarAcc() << "\t" << carPack->getHowFar() << "\t" << strDelivery;
            writeLog(ss.str());
        }catch(...){
            EV << simTime() << " Error on exiting car" << endl;
        }
    }
    //***********************************************************/

    EV << simTime() << " ControllerService::handleEmergencyDirective to Car[" << currentCarID << "] \n";
    sendControlPacket(currentCarID,lastGateIndex);
}
void ControllerService::handleControlDirectives(cMessage *msg){

    if(cPackQ.empty()) return;//in case there's no new vehicle report since last update don't bother

    double acc_ahead = 0.00;double speed_ahead = 0.00;double timeDiff = 0.00;double accAT;double speed_ahead_1=0.0;
    double dist_ahead=0.0;double dist_moved=0.0;double dist_moved_1=0.0;

    bool blnCoalese=true;int currentCarID;
    double carSpace;double carSpeed;simtime_t runAT = simTime();double TransAvg=0;char * strDelivery;
    double now_U,alpha1,alpha2,alpha5,alpha4,alpha3;

    UEcarPacket* carPack;

    now_U=0.0;

    alpha1 = 1.00 - c1;alpha2 = c1;
    alpha5 = -(omega*omega);
    alpha4 = -(c1*omega*(eta + sqrt(eta*eta-1)));
    alpha3 = -((2*eta-(c1*(eta + sqrt(eta*eta-1))))*omega);

    int lastGateIndex;
    std::list< std::map<CarPacKey,UEcarPacket*>::iterator> iteratorList;

    filterSendingMap(cPackQ);

    EV << simTime() << " ControllerService::handleControlDirectives cPackQ Size after Filter = [" << cPackQ.size() << "] \n";

    std::map<int,UEcarPacket*> MapTmpActivePackets;
    for(int i=0;i<par("num_vehicles").intValue();i++){
        MapTmpActivePackets[i]=nullptr;
    }
    bool blnContinue=false;

    for(std::map<ControllerService::CarPacKey,UEcarPacket*>::iterator it=cPackQ.begin(); it!=cPackQ.end();++it){
        UEcarPacket* carPack = it->second;
        if(carPack->getReadTime()> MapaccCalcTime[carPack->getCarID()]){ //Ground truth data has not been superceded by estimates
            MapTmpActivePackets[carPack->getCarID()]=carPack;
            lastGateIndex=carPack->getArrivalGate()->getIndex();
            sumRTT_=sumRTT_ + simTime().dbl()-carPack->getReadTime();
            RTT_counter_++;
            blnContinue=true;
            if(carPack->getExpedite()){
                blnCoalese = false;
            }
        }
    }
    if(RTT_counter_>0){
        TransAvg=sumRTT_/RTT_counter_;//Empirical avg. RTT
        emit(eRTT_, TransAvg);
    }


    /*
    if(simTime().dbl()<par("StartSafetyCheckAt").doubleValue()){
        platoon_gap=5.0;
    }else{
        platoon_gap=par("platoon_gap").doubleValue();
    }
    //*/

    //for(std::map<ControllerService::CarPacKey,UEcarPacket*>::iterator it=cPackQ.begin(); it!=cPackQ.end();++it){
    bool blnPeaceBeStill=false;
    for(int i=0;i<par("num_vehicles").intValue() && blnContinue;i++){
        EV << " ControllerService::handleControlDirectives Checking Creds for Car [" << i << "]" << endl;
        if(MapaccCalcTime[i]==0.0 && MapTmpActivePackets[i]==nullptr) continue;

        EV << " ControllerService::handleControlDirectives Calculating values for Car [" << i << "]" << endl;

        if(MapTmpActivePackets[i]==nullptr){
            currentCarID = i;
            MaplastPacketID[i]=-1;
            MapTmpCreatedTime[i]=0.0;
            EV << "ControllerService::handleControlDirectives using ESTIMATES for Car[" << i << "]" << endl;
            carSpeed=MapvelHistVal[currentCarID];
            timeDiff = simTime().dbl()-MapaccCalcTime[currentCarID];
            carSpeed = carSpeed + (timeDiff*MapaccHistVal[currentCarID]);

            if(currentCarID>0 && MapaccHistVal[currentCarID]<=0){// SAFETY implementation - in case previous acceleration turns into deceleration. Assume slower speed
                PL_Vel = carSpeed;
                now_U = carSpeed;
            }else{
                if(currentCarID==1){
                    acc_ahead = MapaccHistVal[currentCarID-1]; // platoon leader, use actual acceleration
                }else{
                    acc_ahead = MapaccParams[currentCarID-1]; // use controller assigned acceleration
                }
                speed_ahead = MapvelHistVal[currentCarID-1]+((simTime().dbl()-MapaccCalcTime[currentCarID-1])*acc_ahead);
                speed_ahead_1 = MapvelHistVal[currentCarID-1];

                dist_ahead= ((speed_ahead_1+speed_ahead)/2)*(simTime().dbl()-MapaccCalcTime[currentCarID-1]);

                carSpace = MapspaceParams[currentCarID]+dist_ahead;
                carSpace = carSpace-((carSpeed+MapvelHistVal[currentCarID])*0.5*timeDiff);

                EV << "ControllerService::handleControlDirectives CarSpeed: " << carSpeed << ", CarSpace: " << carSpace << ", acc_ahead: " << acc_ahead << ", speed_ahead: " << speed_ahead << endl;

            }
            //*/
        }else{
            carPack = MapTmpActivePackets[i];//it->second;//MapTmpActivePackets[i];
            currentCarID = carPack->getCarID();
            carSpace = carPack->getHowFar();
            carSpeed = carPack->getCarSpeed();
            lastGateIndex=carPack->getArrivalGate()->getIndex();
            MaplastPacketID[i]=carPack->getIDframe();
            MapTmpCreatedTime[i]=carPack->getReadTime();
            if(currentCarID==0){ // Platoon Leader
                //int speedCounter= carPack->getIDframe()%100;
                //now_U = wanted_Speed + 5.0*sin((speedCounter*(4*acos(0.0)))/100);

                if(varSpeedCounter>100){
                    varSpeedCounter=0;
                }
                now_U = wanted_Speed + 5.0*sin((varSpeedCounter*(4*acos(0.0)))/100);varSpeedCounter++;

                EV << simTime() << " ControllerService::handleControlDirectives: Lead Car Speed @ " << carPack->getReadTime() << " = " << carSpeed << endl;
                EV << simTime() << " ControllerService::handleControlDirectives: now_U = " << now_U << endl;

                timeDiff = simTime().dbl()-carPack->getReadTime();
                carSpeed = carSpeed + (timeDiff*carPack->getCarAcc());

                PL_Vel = carSpeed;
                PL_Acc = carPack->getCarAcc();

                emit(LeadSpeed_, PL_Vel);
                emit(LeadAcc_,PL_Acc);

            }else{

                if(currentCarID==1){
                    acc_ahead = MapaccHistVal[currentCarID-1]; // Platoon leader, use actual acceleration
                }else{
                    acc_ahead = MapaccParams[currentCarID-1]; // Use controller assigned acceleration
                }
                speed_ahead = MapvelHistVal[currentCarID-1];

                timeDiff = simTime().dbl()-carPack->getReadTime();
                carSpeed = carSpeed + (timeDiff*carPack->getCarAcc());
                speed_ahead_1 = (carPack->getRelVel()+carPack->getCarSpeed());
                speed_ahead = speed_ahead+(acc_ahead*(simTime().dbl()-MapaccCalcTime[currentCarID-1]));

                dist_ahead= ((speed_ahead_1+speed_ahead)/2)*timeDiff; // trapezoidal area, integration of speed with time to get distance
                carSpace = carSpace+dist_ahead;
                carSpace = carSpace-(((carSpeed+carPack->getCarSpeed())/2)*timeDiff);// initial spacing from radar less trapezoidal area, distance traveled since measurement was made

                //if(currentCarID==1){
                //    emit(FFSpeed_,carSpeed);
                //    emit(FFSpace_,carSpace);
                //}else if(currentCarID==4){
                //    emit(FourSpace_,carSpace);
                //    emit(FourSpeed_,carSpeed);
                //}else if(currentCarID==6){
                //    emit(SixSpace_,carSpace);
                //    emit(SixSpeed_,carSpeed);
                //}else{
                    emit(MidSpace_,carSpace);
                    emit(MidSpeed_,carSpeed);
                //}

            }
        }
        if(MapTmpActivePackets[i]!=nullptr){ //DON'T ASSUME, only use ground truth data, TODO Remove Estimates
            if(currentCarID>0){
                now_U = (alpha1*acc_ahead)+(alpha2*PL_Acc)+(alpha3*(carSpeed-speed_ahead))+(alpha4*(carSpeed-PL_Vel))+(alpha5*(platoon_gap-carSpace));
                //check if the trend is such that the spacing has reduced in two consecutive updates and the current speed is higher than that of preceding vehicle

                if((carSpace <= platoon_gap) && (carSpeed > speed_ahead) && (MapspaceParams[currentCarID] < platoon_gap) && (MapspaceParams[currentCarID] > carSpace)){
                    EV << "ControllerService::handleControlDirectives (carSpeed-speed_ahead), Carspace, RTT  = " << (carSpeed-speed_ahead) << ", " << carSpace << ", " << TransAvg << endl;
                    //blnCoalese = false;
                    //if(((carSpeed+0.5*(now_U*TransAvg))*TransAvg)>=carSpace){
                    //    blnCoalese = false;
                    //}
                }


                /*
                if(!blnPeaceBeStill){
                    if(MaplastPacketID[i]!=-1){
                        if(carPack->getExpedite()){
                            //blnPeaceBeStill = true;
                            blnCoalese = false;
                        }
                    }
                }

                if(blnPeaceBeStill){
                    if(now_U<0){
                        now_U=now_U*1.1;//(1+(1-pow(0.5,rushCounter)));
                    }else{
                        now_U=now_U*0.9;//(1-pow(0.5,rushCounter));
                    }
                }
                */

                if(now_U>par("maxAcceleration").doubleValue()){ //Ensure acceleration is not higher than max acceleration for vehicle type
                    now_U = par("maxAcceleration").doubleValue();
                }else if(now_U < (0-(par("maxDecceleration").doubleValue()))){ //Ensure deceleration is not higher than max deceleration for vehicle type
                    now_U = 0-par("maxDecceleration").doubleValue();
                }
            }
            if(MapTmpActivePackets[i]!=nullptr){
                MapaccHistVal[currentCarID] = carPack->getCarAcc();
                MapvelHistTime[currentCarID] = carPack->getReadTime();
            }else{
                if(currentCarID>0) MapaccHistVal[currentCarID] = now_U; //Keep old acceleration in case of platoon leader
                MapvelHistTime[currentCarID] = simTime().dbl();
            }
            MapvelHistVal[currentCarID] = carSpeed;
            MapspaceParams[currentCarID] = carSpace;
            MapaccCalcTime[currentCarID] = simTime().dbl();
            MapaccParams[currentCarID]= now_U;

            MapSkipMe[currentCarID]=false;

            /**
            if(carSpace>0){
                carSpaceMean=((carSpaceMean*carSpaceCount)+carSpace)/(carSpaceCount+1);
                carSquare=((carSquare*carSpaceCount)+(carSpace*carSpace))/(carSpaceCount+1);
                carSpaceCount++;

                double spaceForce= ((carSpace-carSpaceMean)/(sqrt(carSquare-(carSpaceMean*carSpaceMean))))/((carSpaceMean*carSpaceMean)/carSquare);

                if(spaceForce<0){
                    emit(spaceForce_,(0-spaceForce));
                    SpaceForceMean=((carLowCount*SpaceForceMean)+(0-spaceForce))/(carLowCount+1);
                    carLowCount++;
                }


                //double spaceForce=(carLeast/carSpaceCount);
                emit(spaceMean_,SpaceForceMean);
                if(carSpaceCount>=(par("num_vehicles").intValue()*10)){
                    if(SpaceForceMean>2.5){
                        platoon_gap=platoon_gap*1.1;
                        if(platoon_gap>par("platoon_AltGap").doubleValue()){
                            platoon_gap=par("platoon_AltGap").doubleValue();
                        }

                        EV << simTime() << " ControllerService::handleControlDirectives spaceForce = "<< spaceForce << " So just pull the trigger..." << "\n";
                        //carSpaceCount=0;carSpaceMean=0.0;carSquare=0.0;
                    }else{
                        if(SpaceForceMean<1 && platoon_gap>par("platoon_gap").doubleValue()){
                            platoon_gap=platoon_gap*0.9;
                        }
                        if(platoon_gap<par("platoon_gap").doubleValue()){
                            platoon_gap=par("platoon_gap").doubleValue();
                        }
                    }
                    carSpaceCount=0;carLeast=0;carLowCount=0;
                }
            }
            //**/
            EV << simTime() << " ControllerService::handleControlDirectives Car[" << currentCarID << "] @ simTime = " << MapvelHistTime[currentCarID] << "\n";
            EV << simTime() << " ControllerService::handleControlDirectives Car[" << currentCarID << "] acc_ahead = " << acc_ahead << ", speed_ahead = " << speed_ahead << ", carSpeed = " << carSpeed << ", PL_Vel = " << PL_Vel << ", carSpace = " << carSpace <<"\n";
            EV << simTime() << " ControllerService::handleControlDirectives Car[" << currentCarID << "] Now_U = " << now_U << "\n";


            Serv_ctrlData* ctrlD=new Serv_ctrlData("ctrlData");
            ctrlD->setCarID(currentCarID);ctrlD->setReadTime(MapvelHistTime[currentCarID]);
            ctrlD->setArrivalGate(lastGateIndex);

            if(!(MapTmpActivePackets[i]==nullptr && currentCarID==0)){//Don't use estimates for lead vehicle
                if(!blnCoalese){
                    runAT = runAT + SimTime(100, SIMTIME_US);
                    scheduleAt(runAT, ctrlD);//run at shorter spurts
                    strDelivery=(char*)"1";
                    EV << simTime() << " ControllerService::handleControlDirectives Car[" << currentCarID << "] URLLC delivery \n";
                }else{
                    runAT = runAT + SimTime(500, SIMTIME_US);
                    scheduleAt(runAT, ctrlD);
                    strDelivery=(char*)"0";
                }
            }
            //blnCoalese=true;

            if(MapTmpActivePackets[i]!=nullptr){
                //************************* CAT's MEAO ***********************/
                ControllerService::CarPacKey cpkt = {static_cast<int>(currentCarID),MapvelHistTime[currentCarID]};

                emit(CtrlTime_,runAT-arrivedAt[cpkt].dbl());

                EV << "ControllerService::handleControlDirectives platoonLog_ File = " << platoonLog_ << endl;
                if(strlen(platoonLog_)>0){
                    std::stringstream ss;
                    try{
                        ss << arrivedAt[cpkt] << "\t" << carPack->getReadTime() << "\t" << inet::L3AddressResolver().resolve(carPack->getSourceAddress()) << "\t" << inet::L3AddressResolver().resolve(carPack->getDestinationAddress()) << "\t" << carPack->getCarSpeed() << "\t" << carPack->getCarAcc() << "\t" << carPack->getHowFar() << "\t" << strDelivery;
                        writeLog(ss.str());
                        arrivedAt.erase(arrivedAt.find(cpkt));
                    }catch(...){
                        EV << simTime() << " Error on exiting car" << endl;
                    }
                }
                //***********************************************************/
                std::map<ControllerService::CarPacKey,UEcarPacket*>::iterator it=cPackQ.find(cpkt);
                cleanSendingMap(it);
            }
        }
    }
    /*
    if((2*wanted_Speed*TransAvg)>platoon_gap){
        wanted_Speed=wanted_Speed*0.9;
    }else if((wanted_Speed*TransAvg)<platoon_gap){
        wanted_Speed=wanted_Speed*1.1;
        if(wanted_Speed>par("wanted_Speed").doubleValue()){
            wanted_Speed=par("wanted_Speed").doubleValue();
        }
    }
    //*/
    sumRTT_=0;
    RTT_counter_=0;
}



void ControllerService::handleStartService(cMessage *msg){
    startUp* pkt = check_and_cast<startUp*>(msg);
    inet::L3Address carAddress = inet::L3AddressResolver().resolve(pkt->getUeSimbolicAddress());
    std::vector<inet::L3Address>::iterator it = std::find(SendTo.begin(), SendTo.end(), carAddress);

    if(it != SendTo.end()){
        int idxSend = std::distance(SendTo.begin(), it);
        EV << "ControllerService::handleStartService - UE address " << pkt->getUeSimbolicAddress() << " Entry found" << endl;
        EV << "ControllerService::handleStartService - Replacing MEC Host " << SendFrom.at(idxSend) << " with " << pkt->getMeHostSimbolicAddress() << endl;
        SendFrom.at(idxSend) = inet::L3AddressResolver().resolve(pkt->getMeHostSimbolicAddress());
        std::string strShowAll="";
        for(int j=0;j<SendTo.size();j++){
            strShowAll+=SendTo.at(j).str() + "\t" + SendFrom.at(j).str() + "\n";
        }
        EV << "ControllerService::handleStartService Changement - ShowVector \n" << strShowAll << endl;
    }else{
        EV << "ControllerService::handleStartService - init Static Vectors SendTo [" << SendTo.size() << "]" << endl;
        SendTo.push_back(carAddress);
        SendFrom.push_back(inet::L3AddressResolver().resolve(pkt->getMeHostSimbolicAddress()));
    }
    delete msg;
}

void ControllerService::writeLog(const std::string strLog){
    char filename[strlen(platoonLog_)];
    strcpy(filename, platoonLog_);
    std::fstream appendFileToWorkWith;
    appendFileToWorkWith.open(filename, std::fstream::in | std::fstream::out | std::fstream::app);
    EV << "Trying to Write This to file" << strLog << "\n";
    // If file does not exist, Create new file
    if(!appendFileToWorkWith){
        appendFileToWorkWith.open(filename,  std::fstream::in | std::fstream::out | std::fstream::trunc);
        appendFileToWorkWith << strLog << "\n";
        appendFileToWorkWith.close();
    }else{
        appendFileToWorkWith << strLog << "\n";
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
    std::map<int,double> CleanUp;
    for(std::map<ControllerService::CarPacKey,UEcarPacket*>::iterator it=mMapper.begin(); it!=mMapper.end();++it){
        //if(!firstRun){
        //    firstCar = it->first;
        //    firstRun=true;
        //    continue;
        //}
        CleanUp[it->first.Car_ID]=it->first.packTime;
        //if(firstCar.Car_ID==it->first.Car_ID && firstCar.packTime<it->first.packTime){
        //    checkList.push_back(firstCar);
        //}
        //firstCar = it->first;
    }
    ///*
    for(std::map<ControllerService::CarPacKey,UEcarPacket*>::iterator it=mMapper.begin(); it!=mMapper.end();++it){
        firstCar = it->first;
        if(firstCar.packTime!=CleanUp[firstCar.Car_ID]){
            checkList.push_back(firstCar);
        }
    }
    //*/
    while(!checkList.empty()){
        arrivedAt.erase(arrivedAt.find(checkList.front()));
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
    packet->setCtrlAcc(MapaccParams[CarPos]);
    packet->setCreatedTime(MapTmpCreatedTime[CarPos]);
    packet->setReadTime(MappktReceived[CarPos]);
    packet->setFrameID(MaplastPacketID[CarPos]);
    EV << simTime() << " ControllerService::sendControlPacket sending acceleration for Car[" << CarPos << "] @ "<< SendTo[CarPos] << "  value = " << MapaccParams[CarPos] <<"\n";

    try{
        send(packet, "meAppOut", sendIndex);
    }catch(...){
        return;
    }
    packet = nullptr;
}
