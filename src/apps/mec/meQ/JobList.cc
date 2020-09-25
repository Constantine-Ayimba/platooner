//
// This file is part of an OMNeT++/OMNEST simulation example.
//
// Copyright (C) 2006-2015 OpenSim Ltd.
//
// This file is distributed WITHOUT ANY WARRANTY. See the file
// `license' for details on this and other legal matters.
//

#include "MsgJob.h"
#include "JobList.h"

Define_Module(JobList);

JobList *JobList::defaultInstance = nullptr;

JobList::JobList()
{
    if (defaultInstance == nullptr)
        defaultInstance = this;
}

JobList::~JobList()
{
    if (defaultInstance == this)
        defaultInstance = nullptr;
    for (std::set<MsgJob *>::iterator it = jobs.begin(); it != jobs.end(); ++it)
        (*it)->jobList = nullptr;
}

void JobList::initialize()
{
    WATCH_PTRSET(jobs);
}

void JobList::handleMessage(cMessage *msg)
{
    throw cRuntimeError("this module does not process messages");
}

void JobList::registerJob(MsgJob *job)
{
    jobs.insert(job);
}

void JobList::deregisterJob(MsgJob *job)
{
    std::set<MsgJob *>::iterator it = jobs.find(job);
    ASSERT(it != jobs.end());
    jobs.erase(it);
}

JobList *JobList::getDefaultInstance()
{
    return defaultInstance;
}

const std::set<MsgJob *> JobList::getJobs()
{
    return jobs;
}
