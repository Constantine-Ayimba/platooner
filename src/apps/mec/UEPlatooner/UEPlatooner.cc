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

#define round(x) floor((x) + 0.5)

Define_Module(UEPlatooner);

UEPlatooner::UEPlatooner(){
    recordData = nullptr;
    stopSimulation = nullptr;
}

UEPlatooner::~UEPlatooner(){
    cancelAndDelete(recordData);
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

    sourceSimbolicAddress = (char*)getParentModule()->getFullName();
    destSimbolicAddress = (char*)par("destAddress").stringValue();
    destAddress_ = inet::L3AddressResolver().resolve(destSimbolicAddress);

    recordData = new cMessage("recordData");
    selfStart_ = new cMessage("selfStart");
    initTraffic_ = new cMessage("initTraffic");
    initTraffic();


    plexeTraciVehicle->setActiveController(platooner::ACC);
    traciVehicle->setSpeedMode(0);
}

void UEPlatooner::handleMessage(cMessage *msg)
{
    if (msg->isSelfMessage()){
        if (!strcmp(msg->getName(), "recordData")){
            logVehicleData(plexeTraciVehicle->isCrashed());
            sendCarPacket();
        }else if(!strcmp(msg->getName(), "selfStart")){
            sendStartMEControllerApp();
        }else{
            initTraffic();
        }
    }else if (!strcmp(msg->getName(), "ctrlPack")){
        MEcontrolPacket* ctrlPack = check_and_cast<MEcontrolPacket*>(msg);
        EV << simTime() << " UEPlatooner::handleCtrlMsg accelerate Directive " << ctrlPack->getCtrlAcc() << " m/s^2" << endl;
        EV << " UEPlatooner::handleCtrlMsg @ " << simTime() << " packet Delay: " << (simTime()-ctrlPack->getTimestamp()) << endl;
        if(ctrlPack->getCarID()==CarID){
            if(ctrlPack->getFrameID()!=-1){
                EV << simTime() << " UEPlatooner::handleCtrlMsg for Car[" << ctrlPack->getCarID() << "] Frame-ID = " << ctrlPack->getFrameID() << " Served @ " << ctrlPack->getTimestamp() << endl;
            }
            setAccelerationDirective(ctrlPack->getCtrlAcc(),ctrlPack->getReadTime(),ctrlPack->getCoalese());
        }
    }
}

void UEPlatooner::setAccelerationDirective(const double accDirect,const double ctrlTime,const bool blnCoalese){
    if((int)HowFar==-1 && (int)RelVel==0){
        plexeTraciVehicle->setCruiseControlDesiredSpeed(accDirect);
    }else{
        EV << simTime() << " UEPlatooner::setAccelerationDirective for car[" << myId << "] Back @ 1 " << accDirect << " m/s^2" << endl;
        plexeTraciVehicle->setFixedAcceleration(1, accDirect);
    }
}

void UEPlatooner::initTraffic(){
    cModule* destModule = getModuleByPath(par("destAddress").stringValue());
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

        //Stop response from a dissociated ENodeB.
        //stop_Return = new cPacket("stop_Return");stop_Return->setKind(21381);
        //socket.sendTo(stop_Return, destAddress_, destPort_);


        simtime_t startTime = par("startTime");
        EV << "UEPlatooner::initialize - starting sendStartMEControllerApp() in " << startTime << " seconds " << endl;
        scheduleAt(simTime() + startTime, selfStart_);


        EV << simTime() << " UEPlatooner::initTraffic - binding to port: local:" << localPort_ << " , dest: " << destAddress_.str() << ":" << destPort_ << endl;
        scheduleAt(simTime() + SimTime(100, SIMTIME_MS), recordData);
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

void UEPlatooner::logVehicleData(bool crashed)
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


    CarSpeed = data.speed; CarAcc = data.acceleration; HowFar = distance; RelVel = relSpeed;readTime=data.time;PosX=data.positionX;PosY=data.positionY;

    EV << "UEPlatooner::logVehicleData - Vehicle [" << myId << "]: speed " << data.speed << ", acceleration "
            << data.acceleration << ", Relative Speed " << relSpeed << ", distance_2_front " << distance << "\n";

}

void UEPlatooner::sendStartMEControllerApp()
{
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
    packet->setSourceAddress(sourceSimbolicAddress);
    packet->setDestinationAddress(destSimbolicAddress);

    //identification info
    packet->setUeAppID(getId());

    //other info
    packet->setUeOmnetID(ue->getId());
    packet->setTimestamp(simTime());
    packet->setByteLength(size_);

    socket.sendTo(packet, destAddress_, destPort_);

    //rescheduling
    scheduleAt(simTime() + period_, selfStart_);
}

void UEPlatooner::sendCarPacket()
{
    UEcarPacket* packet = new UEcarPacket("CarPack");

    packet->setType(INFO_UEAPP);
    packet->setMEModuleName("MEControllerApp");
    packet->setRequiredService("ControllerService");

    //connection info
    packet->setSourceAddress(sourceSimbolicAddress);
    packet->setDestinationAddress(destSimbolicAddress);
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

    EV << "UEPlatooner::sendCarPacket - for Car[" << CarID << "] clearance from front vehicle" <<  packet->getHowFar() << "\n";

    EV << simTime() << " UEPlatooner::sendCarPacket for Car[" << CarID << "] Frame-ID = " << iDframe_ << " @ " << packet->getTimestamp() << endl;

    socket.sendTo(packet, destAddress_, destPort_);
    ++iDframe_;

    SimTime runAt = simTime() + SimTime(100, SIMTIME_MS);
    scheduleAt(runAt, recordData);
}
