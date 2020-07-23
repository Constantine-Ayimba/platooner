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
    const char* platoonLog_;
    inet::L3Address destAddress_;
    inet::L3Address pastHost_;

    static const int num_vehicles= 10; //par("num_vehicles").longValue();

    double TmpAccHistVal[num_vehicles];
    double TmpVelHistVal[num_vehicles];
    double TmpSpaceParams[num_vehicles];
    static double TmpAccCalcTime[num_vehicles][num_vehicles];
    static double TmpAccParams[num_vehicles][num_vehicles];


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
    static double accParams[num_vehicles];
    static double speedParams[num_vehicles];
    static double spaceParams[num_vehicles];


    static double velHistTime[num_vehicles];
    static double velHistVal[num_vehicles];
    static double pktReceived[num_vehicles];
    static long lastPacketID[num_vehicles];

    static double accHistVal[num_vehicles];
    static double accCalcTime[num_vehicles];

    static double PL_Acc;
    static double PL_Vel;

    static double maxAcc;

    double c1;
    double eta;//damping ratio
    double omega;//controller bandwidth
    double platoon_gap;
    double head_Time;
    double lambda;
    double wanted_Speed;

    void initTraffic();

    void sendControlPacket(int CarPos,int sendIndex);
    void filterSendingMap(std::map<CarPacKey,UEcarPacket*> &mMapper);
    void cleanSendingMap(std::map<CarPacKey,UEcarPacket*>::iterator &IT);

    protected:
        virtual int numInitStages() const { return inet::NUM_INIT_STAGES; }
        virtual void initialize(int stage);
        virtual void handleMessage(cMessage *msg);
        virtual void writeLog(const std::string strLog);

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
