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
bool ControllerService::blnFirstRun=false;
bool ControllerService::blnSafetyCarAlert=false;
int ControllerService::SafetyCarIndex=0;
int ControllerService::varSpeedCounter=0;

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
    eRTT_ = registerSignal("eRTT");
    LeadAcc_ = registerSignal("LeadAcc");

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
            MaplastPacketID[i]=0;
            MapaccHistVal[i]=0.0;
            MapaccCalcTime[i]=0.0;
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
            EV << "ControllerService::handleMessage calling handleControlDirectives" << endl;
            handleControlDirectives(msg);
        }else if(!strcmp(msg->getName(), "ctrlData")){
            Serv_ctrlData*  ctrlDatapack = check_and_cast<Serv_ctrlData*>(msg);
            EV << simTime() << " ControllerService::handler Planning to send to Car[" << ctrlDatapack->getCarID() << "] \n";
            sendControlPacket(ctrlDatapack->getCarID(),ctrlDatapack->getArrivalGate());
        }else if(!strcmp(msg->getName(), "SafetyProtocol")){
            Serv_ctrlData*  ctrlD2 = check_and_cast<Serv_ctrlData*>(msg);
            sendSafetyPacket(ctrlD2->getCarID(),ctrlD2->getArrivalGate(),ctrlD2->getReadTime());
            EV << simTime() << " ControllerService::handler Sending Safety Packet to Car[" << ctrlD2->getCarID() << "] @ " << ctrlD2->getReadTime() << " \n";
        }else if(!strcmp(msg->getName(), "ResetSafetyIndicator")){
            blnSafetyCarAlert=false;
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
void ControllerService::handleControlDirectives(cMessage *msg){
    if(blnSafetyCarAlert){
        c1=0;
    }else{
        c1=par("c1").doubleValue();
    }
    double now_U;
    double alpha1 = 1.00 - c1;
    double alpha2 = c1;
    double alpha5 = -(omega*omega);
    double alpha4 = -(c1*omega*(eta + sqrt(eta*eta-1)));
    double alpha3 = -((2*eta-(c1*(eta + sqrt(eta*eta-1))))*omega);

    int breakAT;bool blnCoalese=true;int currentCarID;int waitCounter=0;int urLLCs=0;
    double carSpace;double carSpeed;simtime_t runAT = simTime();double TransAvg=0;char * strDelivery;
    int lastGateIndex;
    std::list< std::map<CarPacKey,UEcarPacket*>::iterator> iteratorList;

    filterSendingMap(cPackQ);

    EV << simTime() << " ControllerService::handleControlDirectives cPackQ Size after Filter = [" << cPackQ.size() << "] \n";

    for(std::map<ControllerService::CarPacKey,UEcarPacket*>::iterator it=cPackQ.begin(); it!=cPackQ.end();++it){
        double TmpAccHistVal[par("num_vehicles").intValue()];
        double TmpVelHistVal[par("num_vehicles").intValue()];
        double TmpSpaceParams[par("num_vehicles").intValue()];

        double acc_ahead = 0.00;double speed_ahead = 0.00;double timeDiff = 0.00;double accAT;double speed_ahead_1=0.0;
        double dist_ahead=0.0;double dist_moved=0.0;double dist_moved_1=0.0;double PL_Vel_Up;
        UEcarPacket* carPack = it->second;

        currentCarID = carPack->getCarID();

        carSpace = carPack->getHowFar();
        carSpeed = carPack->getCarSpeed();
        lastGateIndex=carPack->getArrivalGate()->getIndex();
        /*
        if(blnSafetyCarAlert && currentCarID>=SafetyCarIndex && (simTime().dbl()>par("StartSafetyCheckAt").doubleValue())){ // Leading car too close to the one preceding it, issue no acceleration directives to followers
            EV << simTime() << " ControllerService::handleControlDirectives: stopping directive for Car [" << currentCarID << "]" << endl;
            runSafetyService(currentCarID,runAT,carPack->getArrivalGate()->getIndex());
            runAT = runAT + SimTime(10, SIMTIME_MS);
            break;
        }
        //*/

        //if(currentCarID==1) emit(LeadSpeed_, carSpeed);
        TransAvg=sumRTT_/RTT_counter_;//Empirical avg. RTT
        if(currentCarID==0){ // Platoon Leader

            //int speedCounter= carPack->getIDframe()%100;
            //now_U = wanted_Speed + 5.0*sin((speedCounter*(4*acos(0.0)))/100);

            if(varSpeedCounter>100){
                varSpeedCounter=0;
            }
            now_U = wanted_Speed + 5.0*sin((varSpeedCounter*(4*acos(0.0)))/100);varSpeedCounter++;

            EV << simTime() << " ControllerService::handleControlDirectives: Lead Car Speed @ " << carPack->getReadTime() << " = " << carSpeed << endl;

            EV << simTime() << " ControllerService::handleControlDirectives: now_U = " << now_U << endl;


            /*
            timeDiff = simTime().dbl()-carPack->getReadTime();
            if(timeDiff>0.00) carSpeed = carSpeed + (timeDiff*carPack->getCarAcc());

            PL_Vel = carSpeed;

            PL_Acc = (now_U-carSpeed)/timeDiff;

            if(PL_Acc>par("maxAcceleration").doubleValue()){ //Ensure acceleration is not higher than max acceleration for vehicle type
                PL_Acc = par("maxAcceleration").doubleValue();
            }else if(PL_Acc < (0-(par("maxDecceleration").doubleValue()))){ //Ensure deceleration is not higher than max deceleration for vehicle type
                PL_Acc = 0-par("maxDecceleration").doubleValue();
            }
            */
            //For Platoon leader, better accurate old information, than in-accurate current estimates
            PL_Vel = carPack->getCarSpeed();
            PL_Acc = carPack->getCarAcc();


            emit(LeadSpeed_, PL_Vel);
            emit(LeadAcc_,PL_Acc);

        }else{
            if(currentCarID==1){
                acc_ahead = MapaccHistVal[currentCarID-1]; // platoon leader, use actual acceleration
            }else{
                acc_ahead = MapaccParams[currentCarID-1]; // use controller assigned acceleration
            }


            MapaccAheadEstimate[currentCarID]=((carPack->getRelVel()+carPack->getCarSpeed())-MapspeedAheadEstimate[currentCarID])/(carPack->getReadTime()-MapvelHistTime[currentCarID]);
            MapspeedAheadEstimate[currentCarID]=(carPack->getRelVel()+carPack->getCarSpeed())+((simTime().dbl()-carPack->getReadTime())*MapaccAheadEstimate[currentCarID]);


            speed_ahead = MapvelHistVal[currentCarID-1];

            double x_head,v_estimate,x_estimate;

            timeDiff = simTime().dbl()-carPack->getReadTime();
            if(timeDiff>0.00){
                carSpeed = carSpeed + (timeDiff*carPack->getCarAcc());
                speed_ahead_1 = (carPack->getRelVel()+carPack->getCarSpeed());
                speed_ahead = speed_ahead+(acc_ahead*(simTime().dbl()-MapaccCalcTime[currentCarID-1]));

                dist_ahead= ((speed_ahead_1+speed_ahead)/2)*timeDiff; // trapezoidal area, integration of speed with time to get distance
                carSpace = carSpace+dist_ahead;
                carSpace = carSpace-(((carSpeed+carPack->getCarSpeed())/2)*timeDiff);// initial spacing from radar less trapezoidal area, distance traveled since measurement was made

                //carSpace = carSpace + ((speed_ahead-carSpeed)*timeDiff);
            }
            if((MapaccCalcTime[currentCarID]-MapaccCalcTime[currentCarID-1]) > 0.5){
                acc_ahead=MapaccAheadEstimate[currentCarID];
                speed_ahead_1 = (carPack->getRelVel()+carPack->getCarSpeed());
                speed_ahead=MapspeedAheadEstimate[currentCarID];
                dist_ahead= ((speed_ahead_1+speed_ahead)/2)*timeDiff; // trapezoidal area, integration of speed with time to get distance
                carSpace = carPack->getHowFar()+dist_ahead;
                carSpace = carSpace-(((carSpeed+carPack->getCarSpeed())/2)*timeDiff);

                EV << simTime() << "ControllerService::handleControlDirectives using estimated values for leading vehicle last update @ " << MapaccCalcTime[currentCarID-1] << endl;
                if(currentCarID==1){
                    PL_Vel = speed_ahead;
                    PL_Acc = acc_ahead;
                }
            }

            now_U = (alpha1*acc_ahead)+(alpha2*PL_Acc)+(alpha3*(carSpeed-speed_ahead))+(alpha4*(carSpeed-PL_Vel))+(alpha5*(platoon_gap-carSpace));


            if((carSpace <= platoon_gap) && (carSpeed > speed_ahead) && (MapspaceParams[currentCarID] < platoon_gap) && (MapspaceParams[currentCarID] > carSpace)){
                EV << "ControllerService::handleControlDirectives (carSpeed-speed_ahead), Carspace, RTT  = " << (carSpeed-speed_ahead) << ", " << carSpace << ", " << TransAvg << endl;
                blnCoalese = false;

                //if((carPack->getCarAcc()>0) && MapaccHistVal[currentCarID]>0){
                //    blnSafetyCarAlert=true;
                //    SafetyCarIndex=currentCarID;
                //}
            }

            if(simTime().dbl()-carPack->getReadTime() > 0.3){
                blnCoalese = false;
            }

            //In case of communication failure to vehicle ahead, implement emergency stop, don't use history of car ahead in case it may be too quaint
            /*
            x_estimate=(((2*carSpeed)+(now_U*TransAvg))/2)*TransAvg;
            if((carSpace < x_estimate) && (carSpace<(platoon_gap*0.5))){
                now_U=(0-par("maxDecceleration").doubleValue());
                blnSafetyCarAlert=true;
                SafetyCarIndex=currentCarID;
                EV << " ControllerService::handleControlDirectives initializing the safety car protocol for car [" << currentCarID << "]" << endl;
            }
            */

            if(now_U>par("maxAcceleration").doubleValue()){ //Ensure acceleration is not higher than max acceleration for vehicle type
                now_U = par("maxAcceleration").doubleValue();
            }else if(now_U < (0-(par("maxDecceleration").doubleValue()))){ //Ensure deceleration is not higher than max deceleration for vehicle type
                now_U = 0-par("maxDecceleration").doubleValue();
            }
        }


        MapaccHistVal[currentCarID] = carPack->getCarAcc();//(carSpeed-velHistVal[carID])/(carPack->getReadTime()-(velHistTime[carID]));//carPack->getCarAcc();
        MapvelHistTime[currentCarID] = carPack->getReadTime();
        MapvelHistVal[currentCarID] = carSpeed;
        MapspaceParams[currentCarID] = carSpace;
        MapaccCalcTime[currentCarID] = simTime().dbl();
        MapaccParams[currentCarID]= now_U;



        EV << simTime() << " ControllerService::handleControlDirectives Car[" << currentCarID << "] @ simTime = " << carPack->getReadTime() << "\n";
        EV << simTime() << " ControllerService::handleControlDirectives Car[" << currentCarID << "] acc_ahead = " << acc_ahead << ", speed_ahead = " << speed_ahead << ", carSpeed = " << carSpeed << ", PL_Vel = " << PL_Vel << ", carSpace = " << carSpace <<"\n";
        EV << simTime() << " ControllerService::handleControlDirectives Car[" << currentCarID << "] Now_U = " << now_U << "\n";

        for(int i=0;i<SendTo.size();i++){
            TmpAccHistVal[i] = MapaccHistVal[i];
            TmpVelHistVal[i] = MapvelHistVal[i];
            TmpSpaceParams[i] = MapspaceParams[i];
            MapTmpAccCalcTime[currentCarID][i] = MapaccCalcTime[i];
            MapTmpAccParams[currentCarID][i]= MapaccParams[i];
        }

        for(int k=currentCarID+1;k<SendTo.size();k++){
            acc_ahead = TmpAccHistVal[k-1];// MapTmpAccParams[currentCarID][k-1];//TmpAccHistVal[k-1];//
            speed_ahead = TmpVelHistVal[k-1];
            timeDiff = simTime().dbl()-MapTmpAccCalcTime[currentCarID][k];

            carSpeed = TmpVelHistVal[k] + (timeDiff*TmpAccHistVal[k]);
            dist_moved = ((TmpVelHistVal[k]+carSpeed)/2)*timeDiff;

            speed_ahead_1 = speed_ahead+(acc_ahead*(simTime().dbl()-MapTmpAccCalcTime[currentCarID][k-1]));
            dist_moved_1=((speed_ahead+speed_ahead_1)/2)*(simTime().dbl()-MapTmpAccCalcTime[currentCarID][k-1]);

            carSpace = TmpSpaceParams[k]-dist_moved+dist_moved_1;

            speed_ahead = speed_ahead+(acc_ahead*(simTime().dbl()-MapTmpAccCalcTime[currentCarID][k-1]));
            //carSpace = TmpSpaceParams[k] + ((speed_ahead-carSpeed)*timeDiff);

            //accAT=(alpha1*acc_ahead)+(alpha2*PL_Acc)+(alpha3*(carSpeed-speed_ahead))+(alpha4*(carSpeed-PL_Vel_Up))+(alpha5*(platoon_gap-carSpace));
            accAT=(alpha1*acc_ahead)+(alpha2*PL_Acc)+(alpha3*(carSpeed-speed_ahead))+(alpha4*(carSpeed-PL_Vel))+(alpha5*(platoon_gap-carSpace));

            if(accAT>par("maxAcceleration").doubleValue()) {//Ensure acceleration is not higher than max acceleration for vehicle type
                accAT = par("maxAcceleration").doubleValue();
            }else if(accAT<(0-(par("maxDecceleration").doubleValue()))){//Ensure deceleration is not higher than max deceleration for vehicle type
                accAT = 0-par("maxDecceleration").doubleValue();
            }

            TmpAccHistVal[k] = accAT;
            TmpVelHistVal[k] = carSpeed;
            TmpSpaceParams[k] = carSpace;
            MapTmpAccCalcTime[currentCarID][k] = simTime().dbl();
            MapTmpAccParams[currentCarID][k] = accAT;
        }
        Serv_ctrlData* ctrlD=new Serv_ctrlData("ctrlData");
        ctrlD->setCarID(currentCarID);ctrlD->setReadTime(carPack->getReadTime());
        ctrlD->setArrivalGate(carPack->getArrivalGate()->getIndex());

        if(!blnCoalese){
            runAT = runAT + SimTime(3, SIMTIME_MS);
            scheduleAt(runAT, ctrlD);
            strDelivery=(char*)"1";
            EV << simTime() << " ControllerService::handleControlDirectives Car[" << currentCarID << "] URLLC delivery \n";
        }else{
            runAT = runAT + SimTime(10, SIMTIME_MS);
            scheduleAt(runAT, ctrlD);
            strDelivery=(char*)"0";
        }
        blnCoalese=true;

        //************************* CAT's MEAO ***********************/
        ControllerService::CarPacKey cpkt = {static_cast<int>(carPack->getCarID()),carPack->getReadTime()};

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
        cleanSendingMap(it);if(cPackQ.empty()) break;
    }
    if(RTT_counter_>0) emit(eRTT_, (sumRTT_/RTT_counter_));

    if((sumRTT_/RTT_counter_)>1.5){
        //runSafetyService(0,runAT,lastGateIndex);
        blnSafetyCarAlert=true;
        scheduleAt(runAT + SimTime(1000, SIMTIME_MS), new cMessage("ResetSafetyIndicator"));
    }

    sumRTT_=0;
    RTT_counter_=0;
}
void ControllerService::runSafetyService(int CarPos,simtime_t runThisAt,int gateIndex){
    Serv_ctrlData* ctrlD;
    double ReduceFrom=(0-par("maxDecceleration").doubleValue())*0.5;

    double sumGPNumerator;
    double sumGPDenominator=0.5;
    simtime_t When2runThis=runThisAt;

    double speedTotalus=0;
    for(int j=CarPos;j< SendTo.size();j++){
        speedTotalus+=MapvelHistVal[j];
    }
    //ReduceFrom=ReduceFrom*tanh(((speedTotalus/(SendTo.size()-CarPos))-PL_Vel)/PL_Vel);

    //for(int j=SendTo.size()-1;j>=CarPos;j--){
    for(int j=CarPos;j< SendTo.size();j++){
        sumGPNumerator=1-(1/pow(2,(j-CarPos+1)));
        ctrlD=new Serv_ctrlData("SafetyProtocol");
        ctrlD->setArrivalGate(gateIndex);
        ctrlD->setCarID(j);
        ctrlD->setReadTime(ReduceFrom*(sumGPNumerator/sumGPDenominator));// Set Deceleration value as sum of geometric progression

        EV << simTime() << " ControllerService::runSafetyService - Decelerate car[" << j << "] @ " << ctrlD->getReadTime() << endl;

        scheduleAt(When2runThis, ctrlD);
        When2runThis = When2runThis + SimTime(5, SIMTIME_MS);
        ctrlD=nullptr;
    }
    scheduleAt(runThisAt + SimTime(100, SIMTIME_MS), new cMessage("ResetSafetyIndicator"));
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
void ControllerService::handleIncomingReport(cMessage *msg){
    UEcarPacket* carPktTmp = check_and_cast<UEcarPacket*>(msg);
    EV << "ControllerService::handleIncomingReport - for Car[" << carPktTmp->getCarID() << "] Frame-ID = " << carPktTmp->getIDframe() << " @ " << simTime().dbl() << endl;
    //if((simTime().dbl()-carPktTmp->getReadTime())<2){
        ControllerService::CarPacKey cpkt = {static_cast<int>(carPktTmp->getCarID()),carPktTmp->getReadTime()};
        MaplastPacketID[carPktTmp->getCarID()] = carPktTmp->getIDframe();
        MappktReceived[carPktTmp->getCarID()] = simTime().dbl();
        cPackQ[cpkt] = carPktTmp;
        arrivedAt[cpkt] = simTime();

        sumRTT_=sumRTT_ + simTime().dbl()-carPktTmp->getReadTime();
        RTT_counter_++;

        ControlData  = new cMessage("ControlData");
        EV << simTime() << " ControllerService::handleIncomingReport carPktTmp.CarID = [" << carPktTmp->getCarID() << "] packetTime = [" << carPktTmp->getReadTime() << "] \n";
        EV << simTime() << " ControllerService::handleIncomingReport cPackQ Size b4 Filter = [" << cPackQ.size() << "] \n";
        scheduleAt(simTime() + SimTime(10, SIMTIME_MS), ControlData);
    //}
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
    packet->setReadTime(MappktReceived[CarPos]);
    packet->setFrameID(MaplastPacketID[CarPos]);
    EV << simTime() << " ControllerService::sendControlPacket sending acceleration for Car[" << CarPos << "] @ "<< SendTo[CarPos] << "  value = " << MapaccParams[CarPos] <<"\n";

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
        packet->setCtrlAcc(MapTmpAccParams[CarPos][j]);
        packet->setReadTime(0);
        packet->setFrameID(-1);
        //packet->setMEModuleName("MEControllerApp");
        //packet->setRequiredService("ControllerService");
        packet->setType(INFO_MEAPP);
        EV << simTime() << " ControllerService::sendControlPacket Cascading to Car[" << j << "] @ "<< SendTo[j] << "  value = " << MapTmpAccParams[CarPos][j] <<"\n";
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

void ControllerService::sendSafetyPacket(int CarPos,int sendIndex,double deccelerateAt){
    if(!(gate("meAppOut", sendIndex)->isConnected())){
        EV << simTime() << " ControllerService::sendSafetyPacket meAppOut gate is not connected, control packet not sent." << endl;
        return;
    }
    MEcontrolPacket* packet;

    packet = new MEcontrolPacket("ctrlPack");
    packet->setSourceAddress(SendFrom[CarPos].str().c_str());
    packet->setDestinationAddress(SendTo[CarPos].str().c_str());
    EV << simTime() << " ControllerService::sendSafetyPacket sending to " << SendTo[CarPos].str().c_str() << endl;
    packet->setType(INFO_MEAPP);
    packet->setCarID(CarPos);
    packet->setCtrlAcc(deccelerateAt);
    packet->setReadTime(simTime().dbl());
    packet->setFrameID(0);
    EV << simTime() << " ControllerService::sendSafetyPacket sending acceleration for Car[" << CarPos << "] @ "<< SendTo[CarPos] << "  value = " << deccelerateAt <<"\n";

    try{
        send(packet, "meAppOut", sendIndex);
    }catch(...){
        return;
    }
    packet = nullptr;
}

