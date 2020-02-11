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


#define round(x) floor((x) + 0.5)

Define_Module(Controller);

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

    initBaseApp(stage);
    //**
    // avoid multiple initializations
    if (stage!=inet::INITSTAGE_APPLICATION_LAYER)
        return;

    iDframe_ = 0;
    timestamp_ = 0;
    size_ = par("PacketSize");
    localPort_ = par("localPort");
    destPort_ = par("destPort");

    ControlData = new cMessage("ControlData");
    initTraffic_ = new cMessage("initTraffic");
    initTraffic();

    // init statistics collection. round to 0.1 seconds
    //SimTime rounded = SimTime(floor(simTime().dbl() * 1000 + 100), SIMTIME_MS);
    //scheduleAt(rounded, recordData);
    //**/
}

void Controller::handleMessage(cMessage *msg)
{
    if (msg->isSelfMessage())
    {
        if (!strcmp(msg->getName(), "ControlData")){
            sendControlPacket();
        }else{
            initTraffic();
        }
    }
}

void Controller::initTraffic()
{
    std::string destAddress = par("destAddress").stringValue();
    cModule* destModule = getModuleByPath(par("destAddress").stringValue());
    if (destModule == NULL)
    {
        // this might happen when users are created dynamically
        EV << simTime() << "Controller::initTraffic - destination " << destAddress << " not found" << endl;

        simtime_t offset = 0.01; // TODO check value
        scheduleAt(simTime()+offset, initTraffic_);
        EV << simTime() << "Controller::initTraffic - the node will retry to initialize traffic in " << offset << " seconds " << endl;
    }
    else
    {
        delete initTraffic_;

        destAddress_ = inet::L3AddressResolver().resolve(par("destAddress").stringValue());
        socket.setOutputGate(gate("udpOut"));
        socket.bind(localPort_);

        EV << simTime() << "VoIPSender::initialize - binding to port: local:" << localPort_ << " , dest: " << destAddress_.str() << ":" << destPort_ << endl;

        // calculating traffic starting time
        simtime_t startTime = par("startTime");

        // TODO maybe un-necesessary
        // this conversion is made in order to obtain ms-aligned start time, even in case of random generated ones
        simtime_t offset = (round(SIMTIME_DBL(startTime)*1000)/1000);

        scheduleAt(simTime()+startTime, ControlData);
        EV << "\t starting traffic in " << startTime << " seconds " << endl;
    }
}

void Controller::initBaseApp(int stage){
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

    if (stage == 1) {


    }

}

void Controller::sendControlPacket()
{
    carPacket* packet = new carPacket("CarPack");
    //packet->setSize(size);
    packet->setByteLength(size_);
    packet->setIDframe(iDframe_);
    packet->setTimestamp(simTime());
    EV << "Controller::sendControlPacket - Sending frame[" << iDframe_ << "]\n";

    socket.sendTo(packet, destAddress_, destPort_);
    ++iDframe_;
    SimTime rounded = SimTime(floor(simTime().dbl() * 1000 + 100), SIMTIME_MS);
    scheduleAt(rounded, ControlData);
}
