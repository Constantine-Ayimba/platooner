//
//                           SimuLTE
//
// This file is part of a software released under the license included in file
// "license.pdf". This license can be also found at http://www.ltesimulator.com/
// The above file and the present reference are part of the software itself,
// and cannot be removed from it.
//

#include <string.h>
#include <omnetpp.h>
#include <queue>

#ifndef __SIMULTE_CONTROLLERSERVICE_H_
#define __SIMULTE_CONTROLLERSERVICE_H_

#include "apps/mec/MEController/MEcontrolPacket_m.h"
#include "corenetwork/nodes/mec/MEPlatform/MEAppPacket_Types.h"
#include "inet/common/InitStages.h"

#include "apps/mec/UEPlatooner/UEcarPacket_m.h"
#include "corenetwork/nodes/mec/MEPlatform/ControllerService/Serv_ctrlData_m.h"
#include "inet/transportlayer/contract/udp/UDPSocket.h"
#include "inet/networklayer/common/L3AddressResolver.h"
#include "inet/networklayer/ipv4/IPv4Datagram.h"

using namespace omnetpp;
class ControllerService : public cSimpleModule{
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
    char* ueSimbolicAddress;
    char* meHostSimbolicAddress;
    inet::L3Address destAddress_;
    inet::L3Address pastHost_;

    double TmpAccHistVal[10];
    double TmpVelHistVal[10];
    double TmpSpaceParams[10];
    static double TmpAccCalcTime[10][10];
    static double TmpAccParams[10][10];


    struct CarPacKey {
        //CarPacKey(int Car_ID,double packTime){}
        int Car_ID;
        double packTime;
        const bool operator<(CarPacKey const& other) const {
            if (packTime < other.packTime) return true; else
            if (packTime == other.packTime) {
                if (Car_ID < other.Car_ID) return true;
            }
            return false;
        }
    };


    static std::vector<inet::L3Address> SendTo;
    static std::vector<inet::L3Address> SendFrom;
    static std::map<CarPacKey,UEcarPacket*> cPackQ;
    static std::map<int,int> UEPackGates;
    bool blnCoalese;

    static SimTime packetQueueTime;
    static double accParams[10];
    static double speedParams[10];
    static double spaceParams[10];


    static double velHistTime[10];
    static double velHistVal[10];
    static double pktReceived[10];
    static long lastPacketID[10];

    static double accHistVal[10];
    static double accCalcTime[10];

    static double PL_Acc;
    static double PL_Vel;

    static double maxAcc;

    static double c1;
    static double eta;//damping ratio
    static double omega;//controller bandwidth
    static double platoon_gap;
    static double head_Time;
    static double lambda;
    static double wanted_Speed[5];

    void initTraffic();

    void sendControlPacket(int CarPos,int sendIndex);
    void filterSendingMap(std::map<CarPacKey,UEcarPacket*> &mMapper);
    void cleanSendingMap(std::map<CarPacKey,UEcarPacket*>::iterator &IT);

    protected:
        virtual int numInitStages() const { return inet::NUM_INIT_STAGES; }
        virtual void initialize(int stage);
        virtual void handleMessage(cMessage *msg);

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

        // messages for scheduleAt
        cMessage* ControlData;
        cMessage* SafetyCarCode;
        // message to stop the simulation in case of collision
        cMessage* stopSimulation;

        void handleMEAppINFO(MEcontrolPacket* pkt);
};

#endif
