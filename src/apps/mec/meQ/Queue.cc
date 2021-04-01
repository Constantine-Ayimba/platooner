//
// This file is part of an OMNeT++/OMNEST simulation example.
//
// Copyright (C) 2006-2015 OpenSim Ltd.
//
// This file is distributed WITHOUT ANY WARRANTY. See the file
// `license' for details on this and other legal matters.
//

#include "Queue.h"
#include "MsgJob.h"

#include <sstream>
#include <fstream>

Define_Module(Queue);

Queue::Queue()
{
    jobServiced = nullptr;
    endServiceMsg = nullptr;
}

Queue::~Queue()
{
    delete jobServiced;
    cancelAndDelete(endServiceMsg);
}

void Queue::initialize()
{
    droppedSignal = registerSignal("dropped");
    queueingTimeSignal = registerSignal("queueingTime");
    queueLengthSignal = registerSignal("queueLength");
    emit(queueLengthSignal, 0);
    busySignal = registerSignal("busy");
    emit(busySignal, false);

    endServiceMsg = new cMessage("end-service");
    fifo = par("fifo");
    capacity = par("capacity");
    queue.setName("queue");
    ExtQ.setName("External");
    HoldingQ.setName("HoldingQ");
    statLog_= par("fleStats").stringValue();

    LoopDeVega = new cMessage("dumpStats");
    looper_t = par("checkTime").doubleValue();
    if(strlen(statLog_)>0){
        scheduleAt(simTime()+looper_t,LoopDeVega);
    }
}

void Queue::handleMessage(cMessage *msg)
{
    if(msg->isSelfMessage()){
        if (msg == endServiceMsg){
            EV << "JOB Serviced - je pars" << endl;
            endService(jobServiced);
            EV << "Total Service Time as at last packet " << jobServiced->getTotalServiceTime() << endl;
            EV << "Number of jobs in queue " << queue.getLength() << endl;
            howLong=pNgapi*howLong;//(n-1)*previous mean
            avgTotalQ=pNgapi*avgTotalQ;
            pNgapi++;
            avgTotalQ=(avgTotalQ+queue.getLength())/pNgapi;
            howLong=(howLong+jobServiced->getTotalServiceTime().dbl())/pNgapi;
            if (queue.isEmpty()) {
                jobServiced = nullptr;
                emit(busySignal, false);
            }else{
                EV << "Getting job from queue" << endl;
                jobServiced = getFromQueue();
                if(blnExt){
                    avgQ=pNgapiExt*avgQ;
                    pNgapiExt++;
                    avgQ=(avgQ+ExtQ.getLength())/pNgapiExt;
                }
                emit(queueLengthSignal, length());
                simtime_t serviceTime = startService(jobServiced);
                scheduleAt(simTime()+serviceTime, endServiceMsg);
            }
        }else if(!strcmp(msg->getName(),"dumpStats")){
            std::stringstream ss;
            ss << (char *)(getParentModule()->getParentModule()->getFullName()) << "." << (char *)getParentModule()->getFullName();
            std::string LiveAddress = inet::L3AddressResolver().resolve(ss.str().c_str()).str();
            ss.str("");
            if(pNgapi>0){
                ss << LiveAddress << "\t" << howLong << "\t" << avgQ << "\t" << avgTotalQ;
                writeLog(ss.str());
            }
            pNgapi=0;avgQ=0;pNgapiExt=0;avgTotalQ=0;
            scheduleAt(simTime()+looper_t,LoopDeVega);
        }
    }else{
        EV << "New Job on the block" << endl;
        MsgJob *job = new MsgJob("Queue");
        MsgJob *ExtJob = new MsgJob("External");
        arrival(job);

        if(jobServiced == nullptr){
            // processor was idle
            EV << "Processor was idle - starting process" << endl;
            jobServiced = job;MsgHolding=msg;rightIndex=msg->getArrivalGate()->getIndex();
            simtime_t serviceTime = startService(jobServiced);
            scheduleAt(simTime()+serviceTime, endServiceMsg);
        }else{
            // check for container capacity
            EV << "Queue wasn't empty - starting process" << endl;
            if (capacity >= 0 && queue.getLength() >= capacity) {
                EV << "Capacity full! Job dropped.\n";
                if (hasGUI())
                    bubble("Dropped!");
                delete job;
                return;
            }
            HoldingQ.insert(msg);

            if(!(msg->isPacket())){
                ExtQ.insert(ExtJob);
            }

            queue.insert(job);
            GateIndices.push(msg->getArrivalGate()->getIndex());
            job->setQueueCount(job->getQueueCount() + 1);
        }
    }
}
void Queue::writeLog(const std::string strLog){
    char filename[strlen(statLog_)];
    strcpy(filename, statLog_);
    std::fstream appendFileToWorkWith;
    appendFileToWorkWith.open(filename, std::fstream::in | std::fstream::out | std::fstream::app);

    // If file does not exist, Create new file
    if(!appendFileToWorkWith){
        appendFileToWorkWith.open(filename,  std::fstream::in | std::fstream::out | std::fstream::trunc);
        appendFileToWorkWith << simTime() << "\t" << strLog << endl;
        appendFileToWorkWith.close();
    }else{
        appendFileToWorkWith << simTime() << "\t" << strLog << endl;
        appendFileToWorkWith.close();
    }
    return;
}
void Queue::refreshDisplay() const
{
    getDisplayString().setTagArg("i2", 0, jobServiced ? "status/execute" : "");
    getDisplayString().setTagArg("i", 1, queue.isEmpty() ? "" : "cyan");
}

MsgJob *Queue::getFromQueue()
{
    MsgJob *job;
    blnExt=false;
    if (fifo) {
        job = (MsgJob *)queue.pop();
        MsgHolding=(cMessage *)HoldingQ.pop();rightIndex=GateIndices.front();GateIndices.pop();

        EV << "Queue::getFromQueue - Coordinating deletions " << ExtQ.getLength() << endl;
        if(!(MsgHolding->isPacket())){
            ExtQ.pop();
            blnExt=true;
        }
    }
    else {
        job = (MsgJob *)queue.back();MsgHolding=(cMessage *)HoldingQ.back();
        // FIXME this may have bad performance as remove uses linear search
        if(!(MsgHolding->isPacket())){
            ExtQ.remove(ExtQ.back());
            blnExt=true;
        }
        queue.remove(job);HoldingQ.remove(MsgHolding);
    }
    return job;
}

int Queue::length()
{
    return queue.getLength();
}

void Queue::arrival(MsgJob *job)
{
    job->setTimestamp(simTime());
}

simtime_t Queue::startService(MsgJob *job)
{
    // gather queueing time statistics
    simtime_t d = simTime() - job->getTimestamp();
    emit(queueingTimeSignal, d);
    job->setTotalQueueingTime(job->getTotalQueueingTime() + d);
    EV << "Starting service of " << job->getName() << endl;
    job->setTimestamp(simTime());
    return par("serviceTime").doubleValue();
}

void Queue::endService(MsgJob *job)
{
    EV << "Finishing service of " << job->getName() << endl;
    simtime_t d = simTime() - job->getTimestamp();
    job->setTotalServiceTime(job->getTotalServiceTime() + d);

    //delete job;


    if(MsgHolding->isPacket()){
        EV << "Queue::endService - Sending PACKET FROM GATE " << MsgHolding->getArrivalGate()->getIndex() << endl;
        cPacket *cPkt = check_and_cast<cPacket *>(MsgHolding);
        send(cPkt, "out",cPkt->getArrivalGate()->getIndex());
    }else{
        EV << "Queue::endService - Sending MESSAGE FROM GATE " << MsgHolding->getArrivalGate()->getIndex() << endl;
        send(MsgHolding, "out",MsgHolding->getArrivalGate()->getIndex());
    }

}

void Queue::finish()
{
}

