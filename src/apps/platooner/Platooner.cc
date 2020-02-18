//
//                           SimuLTE
//
// This file is part of a software released under the license included in file
// "license.pdf". This license can be also found at http://www.ltesimulator.com/
// The above file and the present reference are part of the software itself,
// and cannot be removed from it.
//

#include <cmath>
#include "apps/platooner/Platooner.h"
#include "platooner/PlexeManager.h"

#define round(x) floor((x) + 0.5)

Define_Module(Platooner);

Platooner::Platooner(){
    recordData = nullptr;
    stopSimulation = nullptr;
}

Platooner::~Platooner(){
    cancelAndDelete(recordData);
    cancelAndDelete(stopSimulation);
}

void Platooner::initialize(int stage)
{
    EV << "Platooner initialize: stage " << stage << endl;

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

    recordData = new cMessage("recordData");
    initTraffic_ = new cMessage("initTraffic");
    initTraffic();

    // init statistics collection. round to 0.1 seconds
    //SimTime rounded = SimTime(floor(simTime().dbl() * 1000 + 100), SIMTIME_MS);
    //scheduleAt(rounded, recordData);
    //**/
}

void Platooner::handleMessage(cMessage *msg)
{
    if (msg->isSelfMessage()){
        if (!strcmp(msg->getName(), "recordData")){
            sendCarPacket();
            logVehicleData(plexeTraciVehicle->isCrashed());
        }else{
            initTraffic();
        }
    }else if (!strcmp(msg->getName(), "ctrlPack")){
        controlPacket* ctrlPack = check_and_cast<controlPacket*>(msg);
        EV << simTime() << " Platooner::handleCtrlMsg accelerate Directive " << ctrlPack->getCtrlAcc() << " m/s" << endl;

        platooner::VEHICLE_DATA VD;
        plexeTraciVehicle->getVehicleData(&VD);

        setAccelerationDirective(ctrlPack->getCtrlAcc(),VD);
    }
}

void Platooner::setAccelerationDirective(const double accDirect,const platooner::VEHICLE_DATA vd){
    // send data about every vehicle to the CACC. this is needed by the consensus controller
    /**
    struct platooner::VEHICLE_DATA vehicleData;
    vehicleData.index = myId;
    vehicleData.acceleration = vd.acceleration;
    vehicleData.length = vd.length;
    vehicleData.positionX = vd.positionX;
    vehicleData.positionY = vd.positionY;
    vehicleData.speed = vd.speed;
    vehicleData.time = vd.time;
    vehicleData.u = accDirect;
    vehicleData.speedX = vd.speedX;
    vehicleData.speedY = vd.speedY;
    vehicleData.angle = vd.angle;
    // send information to CACC
    plexeTraciVehicle->useControllerAcceleration(true);
    plexeTraciVehicle->setVehicleData(&vehicleData);
    //**/
    plexeTraciVehicle->setFixedAcceleration(1,accDirect);

}

void Platooner::initTraffic(){
    std::string destAddress = par("destAddress").stringValue();
    cModule* destModule = getModuleByPath(par("destAddress").stringValue());
    if (destModule == NULL)
    {
        // this might happen when users are created dynamically
        EV << simTime() << "VoIPSender::initTraffic - destination " << destAddress << " not found" << endl;

        simtime_t offset = 0.01; // TODO check value
        scheduleAt(simTime()+offset, initTraffic_);
        EV << simTime() << "VoIPSender::initTraffic - the node will retry to initialize traffic in " << offset << " seconds " << endl;
    }
    else
    {

        destAddress_ = inet::L3AddressResolver().resolve(par("destAddress").stringValue());
        socket.setOutputGate(gate("udpOut"));
        socket.bind(localPort_);

        EV << simTime() << " Platooner::initTraffic - binding to port: local:" << localPort_ << " , dest: " << destAddress_.str() << ":" << destPort_ << endl;

        // calculating traffic starting time
        simtime_t startTime = par("startTime");

        // TODO maybe un-necesessary
        // this conversion is made in order to obtain ms-aligned start time, even in case of random generated ones
        simtime_t offset = (round(SIMTIME_DBL(startTime)*1000)/1000);

        scheduleAt(simTime()+startTime, recordData);
        EV << "\t starting traffic in " << startTime << " seconds " << endl;
    }
}

void Platooner::initBaseApp(int stage){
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

void Platooner::logVehicleData(bool crashed)
{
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


    CarSpeed = data.speed; CarAcc = data.acceleration; HowFar = distance; RelVel = relSpeed;

    EV << "Platooner::logVehicleData - Vehicle [" << myId << "]: speed -  " << data.speed << ", acceleration - "
            << data.acceleration << ", Relative Speed " << relSpeed << ", distance_2_front "
            << distance << ", X " << data.positionX << ", Y "<< data.positionY <<"\n";

}

void Platooner::sendCarPacket()
{
    carPacket* packet = new carPacket("CarPack");
    //packet->setSize(size);
    packet->setByteLength(size_);
    packet->setIDframe(iDframe_);
    packet->setTimestamp(simTime());

    packet->setPlatoonID(platoonID);
    packet->setCarID(CarID);
    packet->setCarSpeed(CarSpeed);
    packet->setCarAcc(CarAcc);
    packet->setHowFar(HowFar);
    packet->setRelVel(RelVel);


    EV << "Platooner::sendCarPacket - Sending frame[" << iDframe_ << "]\n";

    socket.sendTo(packet, destAddress_, destPort_);
    ++iDframe_;
    SimTime rounded = SimTime(floor(simTime().dbl() * 1000 + 100), SIMTIME_MS);
    scheduleAt(rounded, recordData);
}
