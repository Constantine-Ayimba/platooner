//
//                           SimuLTE
//
// This file is part of a software released under the license included in file
// "license.pdf". This license can be also found at http://www.ltesimulator.com/
// The above file and the present reference are part of the software itself,
// and cannot be removed from it.
//

#ifndef _LTE_CONTROLLER_H_
#define _LTE_CONTROLLER_H_

#include <string.h>
#include <omnetpp.h>

#include "inet/transportlayer/contract/udp/UDPSocket.h"
#include "inet/networklayer/common/L3AddressResolver.h"
#include "apps/platooner/carPacket_m.h"


class Controller : public cSimpleModule
{
    inet::UDPSocket socket;

    cMessage* selfSource_;
    //sender

    int iDframe_;
    int size_;
    simtime_t sampling_time;

    cMessage *selfSender_;
    cMessage *initTraffic_;

    simtime_t timestamp_;
    int localPort_;
    int destPort_;
    inet::L3Address destAddress_;

    void initTraffic();

    void sendControlPacket();

  public:
    ~Controller();
    Controller();

  protected:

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
    cMessage* ControlData;
    // message to stop the simulation in case of collision
    cMessage* stopSimulation;

    virtual int numInitStages() const { return inet::NUM_INIT_STAGES; }
    void initialize(int stage);
    void initBaseApp(int stage);
    void handleMessage(cMessage *msg);
};

#endif

