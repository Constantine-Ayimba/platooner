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

#include <sstream>
#include <fstream>
#include <fcntl.h>
#include <ext/stdio_filebuf.h>

Define_Module(MEControllerApp);
void MEControllerApp::initialize(int stage)
{
    EV << "MEControllerApp::initialize: stage " << stage << endl;

    cSimpleModule::initialize(stage);

    if (stage != inet::INITSTAGE_APPLICATION_LAYER)
        return;
    size_ = par("packetSize");
    MigrationLog_=par("meHostMigrationLog");

    timeSinceLastMsg_ = simTime();
    upLatency_= registerSignal("upLatency");


    EV << "MEControllerApp::initialize sending initialization message for " << par("ueSimbolicAddress").stringValue() << endl;
    startUp* pktService = new startUp("startUp");
    pktService->setUeSimbolicAddress((char*)par("ueSimbolicAddress").stringValue());
    pktService->setMeHostSimbolicAddress((char*)par("meHostSimbolicAddress").stringValue());

    pktService->setMEModuleName("MEControllerApp");
    pktService->setRequiredService("ControllerService");
    try{
        send(pktService, "mePlatformOut");
    }catch(...){
        EV << "MEControllerApp::initialize CAUGHT ERROR for " << par("ueSimbolicAddress").stringValue() << endl;
    }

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
        try{
            send(pktService, "mePlatformOut");
        }catch(...){
            EV << "MEControllerApp::finish CAUGHT ERROR for " << par("ueSimbolicAddress").stringValue() << endl;
        }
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
    simtime_t dblDelay;
    if(simTime().dbl()>timeSinceLastMsg_.dbl()) timeSinceLastMsg_ = simTime();
    if(!blnFirstRun_){
        blnFirstRun_=true;
        dblDelay=par("MigrationDelay"); // implement delay due to switching MEC host
        EV << " MEControllerApp::handleUEAppINFO - startUp delayed by Migration Time " << dblDelay << " seconds \n";
        timeSinceLastMsg_+=dblDelay;

        std::stringstream ss;
        ss << getParentModule()->getName() << ".virtualisationInfrastructure";
        try{
            inet::L3Address currentHost=inet::L3AddressResolver().resolve(readMecHost());
            inet::L3Address targetAddress = inet::L3AddressResolver().resolve(ss.str().c_str());
            ss.str("");
            ss << round(simTime().dbl()) << "\t" << currentHost << "\t" << targetAddress << "\t" << dblDelay;
            writeLog(ss.str());
            EV << simTime() << " MEControllerApp::StartApp Module = " << getParentModule()->getName() << endl;

        }catch(...){
            EV << simTime() << " Switching Log error" << endl;
        }

    }
    scheduleAt(timeSinceLastMsg_,msg);
}
void MEControllerApp::writeLog(const std::string strLog){
    char filename[strlen(MigrationLog_)];
    strcpy(filename, MigrationLog_);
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
char* MEControllerApp::readMecHost(){
    std::string strLineRead="";
    try{
        int posix_handle = fileno(::fopen("quo_MecHost.tmp", "r"));
        int flagH = fcntl(posix_handle, F_GETFL, 0);
        int retVal = fcntl(posix_handle, F_SETFL, flagH | O_APPEND);
        if(retVal!=-1){
            __gnu_cxx::stdio_filebuf<char> filebuf(posix_handle, std::ios::in); // 1
            std::istream is(&filebuf); // 2
            getline(is, strLineRead);
        }
    }catch(...){
        writeLog((char*)"readMecHost:: Exception fired");
        strLineRead="";
    }

    char * tab2 = new char [strLineRead.length()+1];
    strcpy (tab2, strLineRead.c_str());
    return tab2;
}

void MEControllerApp::handleUEAppINFO(UEcarPacket* pkt){

    EV << " MEControllerApp::handleUEAppINFO - Finalize creation of " << pkt->getType() << " type MEcontrolPacket" << endl;

    pkt->setMEModuleName("MEControllerApp");
    pkt->setRequiredService("ControllerService");

    pkt->setMEModuleType("lte.apps.mec.MEController.MEControllerApp");
    EV << " MEControllerApp::handleUEAppINFO - Upstream " << pkt->getType() << " type MEcontrolPacket to mePlatform \n";

    try{
        send(pkt, "mePlatformOut");
    }catch(...){
        EV << " MEControllerApp::handleUEAppINFO - CAUGHT ERROR on upstream packet type MEcontrolPacket to mePlatform \n";
    }
}


void MEControllerApp::handleMEAppINFO(MEcontrolPacket* pkt){
    EV << "MEControllerApp::handleMEAppINFO - Finalize creation of " << pkt->getType() << " type MEcontrolPacket" << endl;

    pkt->setTimestamp(simTime());
    pkt->setByteLength(size_);
    pkt->setMEModuleType("lte.apps.mec.MEController.MEControllerApp");
    EV << "MEControllerApp::handleMEAppINFO - Downstream " << pkt->getType() << " type MEcontrolPacket to virtualisationInfrastructure \n";

    try{
        EV << "MEControllerApp::handleMEAppINFO - BEFORE sending packet downstream to virtualisationInfrastructure \n";
        send(pkt, "virtualisationInfrastructureOut");
        EV << "MEControllerApp::handleMEAppINFO - AFTER sending packet downstream to virtualisationInfrastructure \n";
    }catch(...){
        EV << "MEControllerApp::handleMEAppINFO - CAUGHT ERROR on downstream packet type MEcontrolPacket to virtualisationInfrastructure \n";
    }
}

