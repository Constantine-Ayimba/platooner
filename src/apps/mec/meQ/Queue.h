//
// This file is part of an OMNeT++/OMNEST simulation example.
//
// Copyright (C) 2006-2015 OpenSim Ltd.
//
// This file is distributed WITHOUT ANY WARRANTY. See the file
// `license' for details on this and other legal matters.
//

#ifndef __QUEUEING_QUEUE_H
#define __QUEUEING_QUEUE_H

#include "QueueingDefs.h"
#include "MsgJob_m.h"
#include <queue>
#include "inet/networklayer/common/L3AddressResolver.h"
class MsgJob;

/**
 * Abstract base class for single-server queues.
 */
class QUEUEING_API Queue : public cSimpleModule
{
    private:
		simsignal_t droppedSignal;
		simsignal_t queueLengthSignal;
		simsignal_t queueingTimeSignal;
		simsignal_t busySignal;

		MsgJob *jobServiced;
        cMessage *msgServiced;
        cMessage *endServiceMsg;
        cMessage *MsgHolding;
        cMessage *LoopDeVega;
        cQueue queue;
        cQueue HoldingQ;
        cQueue ExtQ;

        int pNgapi=0;
        int pNgapiExt=0;
        double avgQ=0;
        double avgTotalQ=0;
        double howLong=0;

        simtime_t looper_t;

        std::queue<int> GateIndices;
        int rightIndex;
        int capacity;
        bool fifo;
        bool blnExt=false;

        MsgJob *getFromQueue();
        const char *statLog_; // Added for MEC Host platooning
    public:
        Queue();
        virtual ~Queue();
        int length();

    protected:
        virtual void initialize() override;
        virtual void handleMessage(cMessage *msg) override;
        virtual void refreshDisplay() const override;
        virtual void finish() override;

        // hook functions to (re)define behaviour
        virtual void arrival(MsgJob *job);
        virtual simtime_t startService(MsgJob *job);
        virtual void endService(MsgJob *job);
        virtual void writeLog(const std::string strLog);
};

#endif
