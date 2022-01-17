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
#include "apps/mec/meQ/MsgJob.h"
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
    /*
    struct CarPacKey {
        //CarPacKey(int Car_ID,double packTime){}
        int Car_ID;
        double howFar;
        double packTime;
        const bool operator<(CarPacKey const& other) const {
            if (packTime < other.packTime) return true; else
            if (packTime == other.packTime) {
                if (howFar < other.howFar) return true; else
                    if (howFar == other.howFar) {
                        if (Car_ID < other.Car_ID) return true;
                    }
            }
            return false;
        }
    };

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
    */

    struct CarPacKey {
        //CarPacKey(int Car_ID,double packTime){}
        int Car_ID;
        double packTime;
        const bool operator<(CarPacKey const& other) const {
            if (Car_ID < other.Car_ID) return true; else
            if (Car_ID == other.Car_ID) {
                if (packTime < other.packTime) return true;
            }
            return false;
        }
    };

    static bool blnFirstRun;
    static std::map<int,std::map<int,double>> MapTmpAccCalcTime;
    static std::map<int,std::map<int,double>> MapTmpAccParams;

    static double sumRTT_;
    static int RTT_counter_;
    static int carSpaceCount;
    static int carLowCount;
    static int carLeast;
    static double carSpaceMean;
    static double carSpeedMean;
    static double SpaceForceMean;
    static double SpaceForceLow;
    static double carSquare;

    static simtime_t LastSplit;

    static std::vector<inet::L3Address> SendTo;
    static std::vector<inet::L3Address> SendFrom;
    static std::map<CarPacKey,UEcarPacket*> cPackQ;
    static std::map<CarPacKey,simtime_t> arrivedAt;
    static std::map<int,int> UEPackGates;
    bool blnCoalese;

    static std::map<int,double> MapaccParams;
    static std::map<int,double> MapspaceParams;
    static std::map<int,double> MapvelHistTime;
    static std::map<int,double> MapvelHistVal;
    static std::map<int,double> MappktReceived;
    static std::map<int,long> MaplastPacketID;
    static std::map<int,double> MapaccHistVal;
    static std::map<int,double> MapaccCalcTime;

    static std::map<int,double> MapTmpCreatedTime;

    static std::map<int,bool> MapSkipMe;

    static std::map<int,double> MapspeedAheadEstimate;
    static std::map<int,double> MapaccAheadEstimate;
    static std::map<int,double> MapaccAheadEstimateTime;


    static bool blnSafetyCarAlert;
    static int SafetyCarIndex;
    static int varSpeedCounter;


    static std::map<int,double> PL_Acc;
    static std::map<int,double> PL_Vel;
    static std::list<double> LastDelays;
    static int partition_size;

    static double maxAcc;
    static double lastTarget;
    static double ServedPackets;
    static double LateEntries;
    static double AvgDelays;
    static int packetsReceived;

    double c1;
    double eta;//damping ratio
    double omega;//controller bandwidth
    static bool runAgain;
    static double platoon_gap;
    double head_Time;
    double lambda;
    static double wanted_Speed;
    static double slow_Factor;

    void initTraffic();
    void initContext();

    // statistics
    simsignal_t LeadSpeed_;
    simsignal_t FFSpeed_;
    simsignal_t eRTT_;
    simsignal_t RawRTT_;
    simsignal_t LeadAcc_;
    simsignal_t spaceForce_;
    simsignal_t spaceMean_;
    simsignal_t FFSpace_;
    simsignal_t MidSpace_;
    simsignal_t FourSpace_;
    simsignal_t SixSpace_;
    simsignal_t CtrlTime_;
    simsignal_t FourSpeed_;
    simsignal_t SixSpeed_;
    simsignal_t MidSpeed_;
    simsignal_t LastDelay_;

    void sendControlPacket(int CarPos,int sendIndex);
    void filterSendingMap(std::map<CarPacKey,UEcarPacket*> &mMapper);
    void cleanSendingMap(std::map<CarPacKey,UEcarPacket*>::iterator &IT);
    //void cleanSendingMap(ControllerService::CarPacKey &CPK);
    protected:
        virtual int numInitStages() const { return inet::NUM_INIT_STAGES; }
        virtual void initialize(int stage);
        virtual void handleMessage(cMessage *msg);
        virtual void handleIncomingReport(cMessage *msg);
        virtual void handleStartService(cMessage *msg);
        virtual void handleControlDirectives(cMessage *msg);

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
