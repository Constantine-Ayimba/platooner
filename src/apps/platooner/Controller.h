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
#include "inet/networklayer/ipv4/IPv4Datagram.h"
#include "apps/platooner/carPacket_m.h"
#include "apps/platooner/controlPacket_m.h"


class Controller : public cSimpleModule
{
    int serverPort;
    int carID;
    inet::UDPSocket socket;

    cMessage* selfSource_;
    cMessage* initTraffic_;
    //sender

    int iDframe_;
    int size_;
    simtime_t sampling_time;

    cMessage *selfSender_;

    simtime_t timestamp_;
    int localPort_;
    int destPort_;
    inet::L3Address destAddress_;

    static std::vector<inet::L3Address> SendTo;

    static double accParams[10];
    static double speedParams[10];
    static double spaceParams[10];
    static double deltaDirective[9];


    static double velHistTime[10];
    static double velHistVal[10];

    static double accHistVal[10];
    static double accCalcTime[10];

    static double PL_Acc;
    static double PL_Vel;

    static std::vector<simtime_t> sendAt;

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

    double readTime;

    double c1 = 0.5;
    double eta = 1.0;//damping ratio
    double omega = 0.2;//controller bandwidth
    double platoon_gap = 5.0;
    double head_Time = 1.5;
    double lambda = 0.1;
    double wanted_Speed = 20.0;

    // messages for scheduleAt
    cMessage* ControlData;
    // message to stop the simulation in case of collision
    cMessage* stopSimulation;

    virtual int numInitStages() const { return inet::NUM_INIT_STAGES; }
    void initialize(int stage);
    void handleMessage(cMessage *msg);
};

#endif

