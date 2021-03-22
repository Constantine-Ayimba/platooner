//
//                           SimuLTE
//
// This file is part of a software released under the license included in file
// "license.pdf". This license can be also found at http://www.ltesimulator.com/
// The above file and the present reference are part of the software itself,
// and cannot be removed from it.
//

#include <cmath>
#include "apps/mec/UEPlatooner/UEPlatooner.h"
#include "platooner/PlexeManager.h"
#include <fstream>
#include <string>
#include <iostream>
#include <chrono>
#include <thread>
#include <mutex>
#include <condition_variable>

#include <random>

#include <fcntl.h>
#include <ext/stdio_filebuf.h>

#define round(x) floor((x) + 0.5)

Define_Module(UEPlatooner);

UEPlatooner::UEPlatooner(){
    recordData_ = nullptr;
    stopSimulation = nullptr;
}

UEPlatooner::~UEPlatooner(){
    cancelAndDelete(recordData_);
    cancelAndDelete(stopSimulation);
}

void UEPlatooner::initialize(int stage)
{
    EV << "Platooner initialize: stage " << stage << endl;

    cSimpleModule::initialize(stage);

    initBaseApp(stage);
    //**
    // avoid multiple initializations
    if (stage!=inet::INITSTAGE_APPLICATION_LAYER)
        return;
    downLatency_= registerSignal("downLatency");
    packetReady_= registerSignal("packetReady");
    CarParketSentID_= registerSignal("CarParketSentID");
    CarParketRcvdID_= registerSignal("CarParketRcvdID");
    RealRTT_= registerSignal("RealRTT");

    iDframe_ = 0;
    timestamp_ = 0;
    size_ = par("packetSize");
    period_ = par("period");
    localPort_ = par("localPort");
    destPort_ = par("destPort");

    requiredRam = par("requiredRam");
    requiredDisk = par("requiredDisk");
    requiredCpu = par("requiredCpu").doubleValue();

    ue = this->getParentModule();

    sourceSymbolicAddress = (char*)getParentModule()->getFullName();

    strWhatsInStore=readMecHost();
    if(strlen(strWhatsInStore)==0){
        strWhatsInStore=(char*)par("destAddress").stringValue();
    }

    EV << " This is what's in store " << strWhatsInStore << endl;
    destSymbolicAddress = strWhatsInStore;
    destAddress_ = inet::L3AddressResolver().resolve(destSymbolicAddress);
    recordData_ = new cMessage("recordData");
    selfStart_ = new cMessage("selfStart");
    selfStop_ = new cMessage("selfStop");
    initTraffic_ = new cMessage("initTraffic");

    writeUp_ = new cMessage("Writing");

    platoon_gap=par("platoon_gap").doubleValue();

    initTraffic();

    plexeTraciVehicle->setActiveController(platooner::ACC);
    traciVehicle->setSpeedMode(0);
}
void UEPlatooner::refreshConnection(){
    EV << simTime() << " UEPlatooner::refreshConnection attempting a reconnect \n";
    destSymbolicAddress = strWhatsInStore;
    destAddress_ = inet::L3AddressResolver().resolve(destSymbolicAddress);
}

void UEPlatooner::writeLog(const char * strLog){
    char filename[] = "PacketLogs";
    std::fstream appendFileToWorkWith;
    appendFileToWorkWith.open(filename, std::fstream::in | std::fstream::out | std::fstream::app);
    // If file does not exist, Create new file
    if(!appendFileToWorkWith){
        appendFileToWorkWith.open(filename,  std::fstream::in | std::fstream::out | std::fstream::trunc);
        appendFileToWorkWith << simTime().dbl() << "\t" << strLog << "\n";
        appendFileToWorkWith.close();
    }else{
        appendFileToWorkWith << simTime().dbl() << "\t" << strLog << "\n";
        appendFileToWorkWith.close();
    }
}

char* UEPlatooner::readMecHost(){
    std::string strLineRead="";
    try{
        int posix_handle = fileno(::fopen("quo_MecHost.conf", "r"));
        int flagH = fcntl(posix_handle, F_GETFL, 0);
        int retVal = fcntl(posix_handle, F_SETFL, flagH | O_APPEND);
        if(retVal!=-1){
            __gnu_cxx::stdio_filebuf<char> filebuf(posix_handle, std::ios::in); // 1
            std::istream is(&filebuf); // 2
            getline(is, strLineRead);
        }
    }catch(...){
        strLineRead="";
    }

    char * tab2 = new char [strLineRead.length()+1];
    strcpy (tab2, strLineRead.c_str());
    return tab2;
}

void UEPlatooner::handleMessage(cMessage *msg){
    if (msg->isSelfMessage()){
        runFreQ = SimTime(100, SIMTIME_MS);
        if (!strcmp(msg->getName(), "recordData")){
            ///*
            logVehicleData(plexeTraciVehicle->isCrashed());
            bool blnPassThru=false;bool blnAdelante=false;
            if(prev_CarAcc>CarAcc && prev_HowFar>HowFar && prev_RelVel>RelVel && HowFar<(platoon_gap*0.9) && !blnRushRush){
                EV << "UEPlatooner::handleMessage - ALARM!!! approaching too fast for Car["<< CarID << "] @ " << simTime().dbl() << endl;


                //CONTROLLER KNOWS BEST
                //if(CarAcc<0){
                //    CarAcc=CarAcc*1.1;
                //}else{
                //    CarAcc=0;
                //}
                blnHushNow=false;
                blnRushRush=true;
                blnPassThru=true;
                rushCounter=0.0;
            }
            /*
            else if(prev_HowFar<HowFar && prev_RelVel<RelVel && HowFar>(platoon_gap*1.2) && !blnHushNow){
                EV << "UEPlatooner::handleMessage - ALARM!!! Falling behind for Car["<< CarID << "] @ " << simTime().dbl() << endl;

                if(CarAcc<0){
                    CarAcc=0;
                }else{
                    CarAcc=CarAcc+0.2;
                }
                blnRushRush=false;
                blnHushNow=true;
                blnAdelante=true;
                hushNuCounter=1.0;
                setAccelerationDirective(CarAcc);
            }
            /*
            if(blnRushRush && !blnPassThru){
                if(HowFar<(platoon_gap*0.9) && RelVel<0){

                    rushCounter=rushCounter+1.0;
                    if(CarAcc<0){
                        CarAcc=CarAcc*1.1;//(1+(1-pow(0.5,rushCounter)));
                    }else{
                        CarAcc=CarAcc*0.9;//(1-pow(0.5,rushCounter));
                    }
                    setAccelerationDirective(CarAcc);
                }else{
                    blnRushRush=false;rushCounter=0.0;
                }
            }


            else if(blnHushNow && !blnAdelante){
                if(HowFar>(platoon_gap*1.1) && RelVel>0){
                    hushNuCounter=hushNuCounter+1.0;
                    if(CarAcc>0){
                        CarAcc=CarAcc*1.1;//(1+(1-pow(0.5,rushCounter)));
                    }else{
                        CarAcc=CarAcc+0.1;//pow(0.5,hushNuCounter);
                    }
                    setAccelerationDirective(CarAcc);
                }else{
                    blnHushNow=false;hushNuCounter=0.0;
                }
            }
            /*
            if(blnRushRush){
                setAccelerationDirective(CarAcc);
            }
            //*/
            sendCarPacket(blnRushRush);blnRushRush=false;
        }else if(!strcmp(msg->getName(), "selfStart")){
            EV << "UEPlatooner::handleMessage - starting sendStartMEControllerApp() for Car["<< CarID << "] @ " << simTime().dbl() << endl;
            sendStartMEControllerApp();
        }else if(!strcmp(msg->getName(), "selfStop")){
            sendStopMEControllerApp();
        }else{
            initTraffic();
        }
    }else if (!strcmp(msg->getName(), "ctrlPack")){
        MEcontrolPacket* ctrlPack = check_and_cast<MEcontrolPacket*>(msg);
        EV << simTime() << " UEPlatooner::handleCtrlMsg accelerate Directive " << ctrlPack->getCtrlAcc() << " m/s^2" << endl;
        EV << " UEPlatooner::handleCtrlMsg @ " << simTime() << " packet Delay: " << (simTime()-ctrlPack->getTimestamp()) << endl;

        emit(downLatency_,simTime().dbl()-ctrlPack->getTimestamp().dbl());
        if(ctrlPack->getCarID()==CarID){
            if(ctrlPack->getFrameID()!=-1){
                emit(RealRTT_,simTime().dbl()-ctrlPack->getCreatedTime());
                std::string strPOST=std::to_string(CarID)+" "+std::to_string(ctrlPack->getFrameID());
                writeLog(strPOST.c_str());
                if((simTime().dbl()-ctrlPack->getCreatedTime())<0.5){
                    //SAFETY PROTOCOL: RESET reports before response counter
                    reportCount=0;
                    double tmpAcc=ctrlPack->getCtrlAcc();
                    //if(!blnRushRush){
                        EV << simTime() << " UEPlatooner::handleCtrlMsg for Car[" << ctrlPack->getCarID() << "] Frame-ID = " << ctrlPack->getFrameID() << " Served @ " << ctrlPack->getTimestamp() << endl;

                    //}else{
                    //    if(tmpAcc<0){
                    //        tmpAcc=tmpAcc*1.1;
                     //   }else{
                     //       tmpAcc=tmpAcc*0.9;
                      //  }
                    //}
                    setAccelerationDirective(tmpAcc);
                }
            }else if((simTime().dbl()-ctrlPack->getTimestamp().dbl())<0.1){
                setAccelerationDirective(ctrlPack->getCtrlAcc());
                EV << simTime() << " UEPlatooner::handleCtrlMsg for Car[" << ctrlPack->getCarID() << "] working with Estimates, Served @ " << ctrlPack->getTimestamp() << endl;
            }

        }
    }else{
        MEAppPacket* mePkt = check_and_cast<MEAppPacket*>(msg);
        EV << simTime() << " UEPlatooner::handleOtherMessage - Checking possibilities " << endl;
        if (mePkt == 0){
            EV << simTime() << " UEPlatooner::handleUnknown - dropping" << endl;
        }else{
            if(!strcmp(mePkt->getType(), ACK_START_MEAPP)){
                cancelEvent(selfStart_);
                EV << simTime() << " UEPlatooner::handleStartAck - starting periodic updates" << endl;
                TaHandOmAckStartMEControllerApp(mePkt);
            }
            if(!strcmp(mePkt->getType(), ACK_STOP_MEAPP)){
                cancelEvent(selfStop_);
                EV << simTime() << " UEPlatooner::handleStopAck - starting periodic updates" << endl;
                TaHandOmAckStopMEControllerApp(mePkt);
            }
        }
    }
}

void UEPlatooner::setAccelerationDirective(const double accDirect){
    if(CarID==0){//((int)HowFar==-1 && (int)RelVel==0){
        plexeTraciVehicle->setCruiseControlDesiredSpeed(accDirect);
    }else{
        EV << simTime() << " UEPlatooner::setAccelerationDirective for car[" << myId << "] Back @ 1 " << accDirect << " m/s^2" << endl;
        plexeTraciVehicle->setFixedAcceleration(1, accDirect);
    }
}

void UEPlatooner::initTraffic(){
    EV << simTime() << " UEPlatooner::initTraffic MecHost is " << strWhatsInStore << endl;
    cModule* destModule = getModuleByPath(strWhatsInStore);//getModuleByPath(par("destAddress").stringValue());//
    if (destModule == NULL){
        // this might happen when users are created dynamically
        EV << simTime() << " UEPlatooner::initTraffic - destination " << destAddress_.str() << " not found" << endl;

        simtime_t offset = 0.01; // TODO check value
        scheduleAt(simTime() + SimTime(10, SIMTIME_MS), initTraffic_);
        EV << simTime() << " UEPlatooner::initTraffic - the node will retry to initialize traffic in " << offset << " seconds " << endl;
    }else{
        delete initTraffic_;
        socket.setOutputGate(gate("udpOut"));
        socket.bind(localPort_);
        simtime_t startTime = par("startTime");
        EV << "UEPlatooner::initialize - starting sendStartMEControllerApp() in " << startTime.dbl() << " seconds " << endl;
        scheduleAt(simTime() + startTime, selfStart_);
    }
}

void UEPlatooner::initBaseApp(int stage){
    if (stage == 0) {
        char strMsg[] = "BaseApp::initialize Stage 0 start";
        if (getEnvir()->isGUI())
            getParentModule()->getParentModule()->bubble(strMsg);

        // set names for output vectors
        // distance from front vehicle
        distanceOut.setName("distance");
        // relative speed w.r.t. front vehicle
        relSpeedOut.setName("relativeSpeed");
        // vehicle id
        nodeIdOut.setName("nodeId");
        // current speed
        speedOut.setName("speed");
        // vehicle position
        posxOut.setName("posx");
        posyOut.setName("posy");
        // vehicle acceleration
        accelerationOut.setName("acceleration");
        controllerAccelerationOut.setName("controllerAcceleration");
    }

    if (stage == 1){
        mobility = veins::TraCIMobilityAccess().get(getParentModule());
        traci = mobility->getCommandInterface();
        traciVehicle = mobility->getVehicleCommandInterface();
        //positionHelper = veins::FindModule<platooner::BasePositionHelper*>::findSubModule(getParentModule());
        //myId = positionHelper->getId();//std::stoi(mobility->getExternalId());//
        myId = std::stoi(mobility->getExternalId());

        auto plexe = veins::FindModule<platooner::PlexeManager*>::findGlobalModule();
        ASSERT(plexe);
        plexeTraci = plexe->getCommandInterface();
        plexeTraciVehicle.reset(new platooner::traci::CommandInterface::Vehicle(plexeTraci, mobility->getExternalId()));
        platoonID = 1;//positionHelper->getPlatoonId();
        CarID = myId;
    }
}


void UEPlatooner::logVehicleData(bool crashed){
    // get distance and relative speed w.r.t. front vehicle
    double distance, relSpeed;
    platooner::VEHICLE_DATA data;
    plexeTraciVehicle->getRadarMeasurements(distance, relSpeed);
    plexeTraciVehicle->getVehicleData(&data);
    if (crashed) {
        distance = 0;
        stopSimulation = new cMessage("stopSimulation");
        scheduleAt(simTime() + SimTime(1, SIMTIME_MS), stopSimulation);
    }
    // write data to output files
    distanceOut.record(distance);
    relSpeedOut.record(relSpeed);
    nodeIdOut.record(myId);
    accelerationOut.record(data.acceleration);
    controllerAccelerationOut.record(data.u);
    speedOut.record(data.speed);
    posxOut.record(data.positionX);
    posyOut.record(data.positionY);


    CarSpeed = data.speed; CarAcc = data.acceleration; HowFar = distance; RelVel = relSpeed;readTime=data.time;PosX=data.positionX;PosY=data.positionY;

    EV << "UEPlatooner::logVehicleData - Vehicle [" << myId << "]: speed " << data.speed << ", acceleration "
            << data.acceleration << ", Relative Speed " << relSpeed << ", distance_2_front " << distance << "\n";

}

void UEPlatooner::sendStartMEControllerApp(){
    if(strcmp (destSymbolicAddress,strWhatsInStore) != 0){
        EV << simTime() << " UEPlatooner::sendStartMEControllerApp Host Changed, getting into gear \n";
        refreshConnection();
        if(selfStart_!= NULL) cancelEvent(selfStart_);
        scheduleAt(simTime() + SimTime(0, SIMTIME_MS), selfStart_);
        return;
    }
    EV << simTime() << " UEPlatooner::sendStartMEControllerApp - Sending " << START_MEAPP << " type UEcarPacket\n";
    UEcarPacket* packet = new UEcarPacket();

    //instantiation requirements and info
    packet->setType(START_MEAPP);
    packet->setMEModuleType("lte.apps.mec.MEController.MEControllerApp");
    packet->setMEModuleName("MEControllerApp");
    packet->setRequiredService("ControllerService");
    packet->setRequiredRam(requiredRam);
    packet->setRequiredDisk(requiredDisk);
    packet->setRequiredCpu(requiredCpu);

    //connection info
    packet->setSourceAddress(sourceSymbolicAddress);
    packet->setDestinationAddress(destSymbolicAddress);

    //identification info
    packet->setUeAppID(getId());

    //other info
    packet->setUeOmnetID(ue->getId());
    packet->setTimestamp(simTime());
    packet->setByteLength(size_);

    socket.sendTo(packet, destAddress_, destPort_);
    if(!selfStart_->isScheduled()){
        scheduleAt(simTime()+ SimTime(10, SIMTIME_MS), selfStart_);
    }
}

void UEPlatooner::sendStopMEControllerApp(){

    EV << "UEPlatooner::sendStopMEControllerApp - Sending " << STOP_MEAPP <<" type UEcarPacket\n";

    UEcarPacket* packet = new UEcarPacket();

    //termination requirements and info
    packet->setType(STOP_MEAPP);
    packet->setMEModuleType("lte.apps.mec.MEController.MEControllerApp");
    packet->setMEModuleName("MEControllerApp");
    packet->setRequiredService("ControllerService");
    packet->setRequiredRam(requiredRam);
    packet->setRequiredDisk(requiredDisk);
    packet->setRequiredCpu(requiredCpu);

    //USE Addresses for previous connection not the present one in quo_MecHost file!!!!!!!!!!!!!
    packet->setSourceAddress(sourceSymbolicAddress);
    packet->setDestinationAddress(pastDestSymbolicAddress);

    //identification info
    packet->setUeAppID(getId());

    //other info
    packet->setUeOmnetID(ue->getId());
    packet->setTimestamp(simTime());
    packet->setByteLength(size_);

    socket.sendTo(packet, pastDestAddress_, destPort_);

    //rescheduling
    EV << "UEPlatooner::sendStopMEControllerApp - packet->getType() = " << packet->getType() << endl;

    if(!selfStop_->isScheduled()){
        scheduleAt(simTime() + SimTime(30, SIMTIME_MS), selfStop_);
    }
}

void UEPlatooner::TaHandOmAckStartMEControllerApp(MEAppPacket* pkt){
    EV << "UEPlatooner::TaHandOmAckStartMEControllerApp - Received " << pkt->getType() << " from: "<< pkt->getSourceAddress() << endl;
    cancelEvent(selfStart_);
    //scheduling start
    if(!recordData_->isScheduled()){
        if(simTime().dbl()<30){
            scheduleAt(simTime() + SimTime(100, SIMTIME_MS), recordData_);
            EV << "UEPlatooner::TaHandOmAckStartMEControllerApp - Starting traffic in 0.1 seconds " << endl;
        }else{
            scheduleAt(simTime() + SimTime(0, SIMTIME_MS), recordData_);
            EV << "UEPlatooner::TaHandOmAckStartMEControllerApp - Starting traffic in 0.1 seconds " << endl;
        }
    }
}
void UEPlatooner::TaHandOmAckStopMEControllerApp(MEAppPacket* pkt){
    EV << "UEPlatooner::TaHandOmAckStopMEControllerApp - Received " << pkt->getType() << " from: "<< pkt->getSourceAddress() << endl;

    //updating runtime color of the car icon background
    ue->getDisplayString().setTagArg("i",1, "white");
    cancelEvent(selfStop_);
}

void UEPlatooner::sendCarPacket(bool blnExpedite){
    strWhatsInStore=readMecHost();
    while(strlen(strWhatsInStore)==0){
        std::this_thread::sleep_for(std::chrono::milliseconds((rand() % 3) + 1));
        strWhatsInStore=readMecHost();
    }

    if(strcmp (destSymbolicAddress,strWhatsInStore) != 0){
        EV << simTime() << " UEPlatooner::sendCarPacket Host Changed, cancelling old scheduled messages \n";

        cancelEvent(recordData_);cancelEvent(selfStop_);cancelEvent(selfStart_);

        pastDestSymbolicAddress=destSymbolicAddress;
        pastDestAddress_ = destAddress_;
        //scheduleAt(simTime() + SimTime(1, SIMTIME_MS), selfStop_);
        scheduleAt(simTime() + SimTime(1, SIMTIME_MS), selfStart_);
        scheduleAt(simTime() + SimTime(30, SIMTIME_MS), recordData_);
        return;
    }

    UEcarPacket* packet = new UEcarPacket("CarPack");
    packet->setType(INFO_UEAPP);
    packet->setMEModuleName("MEControllerApp");
    packet->setRequiredService("ControllerService");

    //connection info
    packet->setSourceAddress(sourceSymbolicAddress);
    packet->setDestinationAddress(destSymbolicAddress);
    packet->setUeAppID(getId());

    packet->setByteLength(size_);
    packet->setIDframe(iDframe_);
    packet->setTimestamp(simTime());

    packet->setPlatoonID(platoonID);
    packet->setCarID(CarID);
    packet->setCarSpeed(CarSpeed);
    packet->setCarAcc(CarAcc);
    packet->setHowFar(HowFar);
    packet->setRelVel(RelVel);
    packet->setReadTime(readTime);
    packet->setPosX(PosX);packet->setPosY(PosY);

    packet->setExpedite(blnExpedite);

    lastPacketiD=iDframe_; prev_HowFar=HowFar;prev_RelVel=RelVel;prev_CarAcc=CarAcc;

    EV << "UEPlatooner::sendCarPacket - for Car[" << CarID << "] clearance from front vehicle" <<  packet->getHowFar() << "\n";

    EV << simTime() << " UEPlatooner::sendCarPacket for Car[" << CarID << "] Frame-ID = " << iDframe_ << " @ " << packet->getTimestamp() << endl;

    socket.sendTo(packet, destAddress_, destPort_);

    std::string strPOST=std::to_string(CarID)+" "+std::to_string(iDframe_);
    writeLog(strPOST.c_str());

    ++iDframe_;
    emit(packetReady_,1);

    //SAFETY PROTOCOL, count the number of reports sent
    reportCount++;

    SimTime runAt = simTime() + runFreQ;//+ SimTime(100, SIMTIME_MS);
    scheduleAt(runAt, recordData_);
}
