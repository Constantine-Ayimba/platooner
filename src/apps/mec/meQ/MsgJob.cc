//
// This file is part of an OMNeT++/OMNEST simulation example.
//
// Copyright (C) 2006-2015 OpenSim Ltd.
//
// This file is distributed WITHOUT ANY WARRANTY. See the file
// `license' for details on this and other legal matters.
//

#include <algorithm>
#include "MsgJob.h"
#include "JobList.h"

MsgJob::MsgJob(const char *name, int kind, JobList *jobList) : MsgJob_Base(name, kind)
{
    parent = nullptr;
    if (jobList == nullptr && JobList::getDefaultInstance() != nullptr)
        jobList = JobList::getDefaultInstance();
    this->jobList = jobList;
    if (jobList != nullptr)
        jobList->registerJob(this);
}

MsgJob::MsgJob(const MsgJob& job)
{
    setName(job.getName());
    operator=(job);
    parent = nullptr;
    jobList = job.jobList;
    if (jobList != nullptr)
        jobList->registerJob(this);
}

MsgJob::~MsgJob()
{
    if (parent)
        parent->childDeleted(this);
    for (int i = 0; i < (int)children.size(); i++)
        children[i]->parentDeleted();
    if (jobList != nullptr)
        jobList->deregisterJob(this);
}

MsgJob& MsgJob::operator=(const MsgJob& job)
{
    if (this == &job)
        return *this;
    MsgJob_Base::operator=(job);
    // leave parent and jobList untouched
    return *this;
}

MsgJob *MsgJob::getParent()
{
    return parent;
}

void MsgJob::setParent(MsgJob *parent)
{
    this->parent = parent;
}

int MsgJob::getNumChildren() const
{
    return children.size();
}

MsgJob *MsgJob::getChild(int k)
{
    if (k < 0 || k >= (int)children.size())
        throw cRuntimeError(this, "child index %d out of bounds", k);
    return children[k];
}

void MsgJob::makeChildOf(MsgJob *parent)
{
    parent->addChild(this);
}

void MsgJob::addChild(MsgJob *child)
{
    child->setParent(this);
    ASSERT(std::find(children.begin(), children.end(), child) == children.end());
    children.push_back(child);
}

void MsgJob::parentDeleted()
{
    parent = nullptr;
}

void MsgJob::childDeleted(MsgJob *child)
{
    std::vector<MsgJob *>::iterator it = std::find(children.begin(), children.end(), child);
    ASSERT(it != children.end());
    children.erase(it);
}

