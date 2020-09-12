//
//                           SimuLTE
//
// This file is part of a software released under the license included in file
// "license.pdf". This license can be also found at http://www.ltesimulator.com/
// The above file and the present reference are part of the software itself,
// and cannot be removed from it.
//


#include <string.h>
#include <iostream>
#include "MEControllerApp.h"
#include "apps/mec/MEController/startUp_m.h"
#include <chrono>
#include <thread>

Define_Module(MEControllerApp);
void MEControllerApp::initialize(int stage)
{
    EV << "MEControllerApp::initialize: stage " << stage << endl;

    cSimpleModule::initialize(stage);

    if (stage != inet::INITSTAGE_APPLICATION_LAYER)
        return;
    size_ = par("packetSize");
    timeSinceLastMsg_ = simTime();
    upLatency_= registerSignal("upLatency");

    EV << "MEControllerApp::initialize sending initialization message for " << par("ueSimbolicAddress").stringValue() << endl;
    startUp* pktService = new startUp("startUp");
    pktService->setUeSimbolicAddress((char*)par("ueSimbolicAddress").stringValue());
    pktService->setMeHostSimbolicAddress((char*)par("meHostSimbolicAddress").stringValue());

    pktService->setMEModuleName("MEControllerApp");
    pktService->setRequiredService("ControllerService");
    send(pktService, "mePlatformOut");

}

void MEControllerApp::finish(){
    //SEND UP to Controller Service to halt messages with old mecHost as sendFrom
    /*******************/
    blnFirstRun_=false;
    if(gate("mePlatformOut")->isConnected()){
        startUp* pktService = new startUp("shutDown");
        pktService->setUeSimbolicAddress((char*)par("ueSimbolicAddress").stringValue());
        pktService->setMeHostSimbolicAddress((char*)par("meHostSimbolicAddress").stringValue());

        pktService->setMEModuleName("MEControllerApp");
        pktService->setRequiredService("ControllerService");
        send(pktService, "mePlatformOut");
    }
    /***********************/
}

void MEControllerApp::handleMessage(cMessage *msg){
    if(msg->isSelfMessage()){
        UEcarPacket* carPktTmp = check_and_cast<UEcarPacket*>(msg);
        EV << " MEControllerApp::handleMessage - for Car[" << carPktTmp->getCarID() << "] Frame-ID = " << carPktTmp->getIDframe() << " @ " << simTime() << endl;
        if(!strcmp(carPktTmp->getType(), INFO_UEAPP)) handleUEAppINFO(carPktTmp);
    }else if (!strcmp(msg->getName(), "CarPack")){
        UEcarPacket* carPktTmp = check_and_cast<UEcarPacket*>(msg);
        emit(upLatency_,simTime().dbl()-carPktTmp->getTimestamp().dbl());
        handleProcDelay(msg); // model process delay
    }else{
        MEcontrolPacket* pkt = check_and_cast<MEcontrolPacket*>(msg);
        if(!strcmp(pkt->getType(), INFO_MEAPP)) handleMEAppINFO(pkt);
    }
}
void MEControllerApp::handleProcDelay(cMessage *msg){
    int intDelay=(int)(par("MecHostDelay").doubleValue()*1000);
    EV << " MEControllerApp::handleUEAppINFO - Upstream delayed by " << intDelay << " milliseconds \n";
    if(simTime().dbl()>timeSinceLastMsg_.dbl()) timeSinceLastMsg_ = simTime();
    timeSinceLastMsg_+=SimTime(intDelay, SIMTIME_MS);
    if(!blnFirstRun_){
        blnFirstRun_=true;
        intDelay=(int)(par("MigrationDelay").doubleValue()*1000); // implement delay due to switching MEC host
        EV << " MEControllerApp::handleUEAppINFO - startUp delayed by Migration Time " << intDelay << " milliseconds \n";
        timeSinceLastMsg_+=SimTime(intDelay, SIMTIME_MS);
    }
    scheduleAt(timeSinceLastMsg_,msg);
}

void MEControllerApp::handleUEAppINFO(UEcarPacket* pkt){

    EV << " MEControllerApp::handleUEAppINFO - Finalize creation of " << pkt->getType() << " type MEcontrolPacket" << endl;

    pkt->setMEModuleName("MEControllerApp");
    pkt->setRequiredService("ControllerService");

    pkt->setMEModuleType("lte.apps.mec.MEController.MEControllerApp");
    EV << " MEControllerApp::handleUEAppINFO - Upstream " << pkt->getType() << " type MEcontrolPacket to VirtualisationManager \n";
    send(pkt, "mePlatformOut");
}


void MEControllerApp::handleMEAppINFO(MEcontrolPacket* pkt){
    EV << "MEControllerApp::handleMEAppINFO - Finalize creation of " << pkt->getType() << " type MEcontrolPacket" << endl;

    pkt->setTimestamp(simTime());
    pkt->setByteLength(size_);
    pkt->setMEModuleType("lte.apps.mec.MEController.MEControllerApp");
    EV << "MEControllerApp::handleMEAppINFO - Downstream " << pkt->getType() << " type MEcontrolPacket to VirtualisationManager \n";
    send(pkt, "virtualisationInfrastructureOut");
}

