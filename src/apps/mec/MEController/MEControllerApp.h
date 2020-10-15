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
#include <queue>

#include "apps/mec/MEController/MEcontrolPacket_m.h"
#include "apps/mec/UEPlatooner/UEcarPacket_m.h"
#include "inet/networklayer/ipv4/IPv4Datagram.h"
#include "corenetwork/nodes/mec/MEPlatform/MEAppPacket_Types.h"
#include "inet/networklayer/common/L3AddressResolver.h"

class MEControllerApp : public cSimpleModule{

    int size_;
    simtime_t timeSinceLastMsg_;

    bool blnFirstRun_=false;
    const char * MigrationLog_;
    //Stats
    simsignal_t upLatency_;
  protected:
    virtual int numInitStages() const { return inet::NUM_INIT_STAGES; }
    void initialize(int stage);
    void finish();
    void handleMessage(cMessage *msg);
    void handleMEAppINFO(MEcontrolPacket* pkt);
    void handleUEAppINFO(UEcarPacket* pkt);
    void handleProcDelay(cMessage *msg);
    void writeLog(const std::string strLog);
    char* readMecHost();
};


#endif

