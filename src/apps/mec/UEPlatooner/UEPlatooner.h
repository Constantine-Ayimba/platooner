//
//                           SimuLTE
//
// This file is part of a software released under the license included in file
// "license.pdf". This license can be also found at http://www.ltesimulator.com/
// The above file and the present reference are part of the software itself,
// and cannot be removed from it.
//

#ifndef _LTE_PLATOONER_H_
#define _LTE_PLATOONER_H_

#include <string.h>
#include <omnetpp.h>

#include "veins/modules/mobility/traci/TraCIMobility.h"
#include "platooner/mobility/CommandInterface.h"
#include "platooner/CC_Const.h"
#include "platooner/utilities/BasePositionHelper.h"

#include "inet/transportlayer/contract/udp/UDPSocket.h"
#include "inet/networklayer/common/L3AddressResolver.h"
#include "apps/mec/UEPlatooner/UEcarPacket_m.h"
#include "apps/mec/MEController/MEcontrolPacket_m.h"
#include "corenetwork/nodes/mec/MEPlatform/MEAppPacket_Types.h"
#include "apps/mec/warningAlert/packets/WarningAlertPacket_m.h"


class UEPlatooner : public cSimpleModule
{
    inet::UDPSocket socket;

    cMessage* selfSource_;
    cMessage *selfStart_;
    cMessage *selfStop_;
    //sender

    long iDframe_;
    long lastPacketiD;
    int size_;
    simtime_t period_;
    SimTime runFreQ;
    int platoonID, CarID;
    double CarSpeed, CarAcc;
    double HowFar, RelVel;
    double readTime;
    double PosX,PosY;
    double platoon_gap;

    double lastDelay;

    double prev_HowFar, prev_RelVel,prev_CarAcc;

    simtime_t sampling_time;

    cModule* ue;
    cMessage *selfSender_;
    cMessage *initTraffic_;
    cMessage *writeUp_;

    //In case of HandOver during a transmission  to new EnodeB before old one responds
    cPacket *stop_Return;

    //Stats
    simsignal_t downLatency_;
    simsignal_t packetReady_;
    simsignal_t CarParketSentID_;
    simsignal_t CarParketRcvdID_;
    simsignal_t RealRTT_;

    char* sourceSymbolicAddress;            //Ue[x]
    char* destSymbolicAddress;              //meHost.virtualisationInfrastructure
    char* pastDestSymbolicAddress;
    char* strWhatsInStore;

    int reportCount=0;


    //resources required
    int requiredRam;
    int requiredDisk;
    double requiredCpu;

    simtime_t timestamp_;
    int localPort_;
    int destPort_;
    bool lateFlag_;
    bool runFast;
    inet::L3Address destAddress_;
    inet::L3Address pastDestAddress_;

    void initTraffic();

    void sendCarPacket(bool blnExpedite = false);


  public:
    ~UEPlatooner();
    UEPlatooner();

  protected:
    int myId;

    veins::TraCIMobility* mobility;
    veins::TraCICommandInterface* traci;
    veins::TraCICommandInterface::Vehicle* traciVehicle;
    platooner::traci::CommandInterface* plexeTraci;
    std::unique_ptr<platooner::traci::CommandInterface::Vehicle> plexeTraciVehicle;

    // determines position and role of each vehicle
    platooner::BasePositionHelper* positionHelper;
    virtual void logVehicleData(bool crashed = false);
    virtual void writeLog(const char * strLog);
    virtual void setAccelerationDirective(const double accDirect);

    // output vectors for mobility stats
    // id of the vehicle
    cOutVector nodeIdOut;
    // distance and relative speed
    cOutVector distanceOut, relSpeedOut;
    // speed and position
    cOutVector speedOut, posxOut, posyOut;
    // real acceleration and controller acceleration
    cOutVector accelerationOut, controllerAccelerationOut;

    // messages for scheduleAt
    cMessage* recordData_;
    // message to stop the simulation in case of collision
    cMessage* stopSimulation;

    bool blnRushRush = false;double rushCounter=0.0;
    bool blnHushNow = false;double hushNuCounter=0.0;

    virtual int numInitStages() const { return inet::NUM_INIT_STAGES; }
    void initialize(int stage);
    void initBaseApp(int stage);
    void handleMessage(cMessage *msg);
    void TaHandOmAckStartMEControllerApp(MEAppPacket* pkt);
    void TaHandOmAckStopMEControllerApp(MEAppPacket* pkt);

    void sendStartMEControllerApp();
    void sendStopMEControllerApp();
    void refreshConnection();
    char* readMecHost();
};

#endif

