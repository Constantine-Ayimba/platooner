#include <string.h>
#include <omnetpp.h>

using namespace omnetpp;
class Migrator : public cSimpleModule{
    protected:
        void initialize(int stage) override;
        virtual void handleMessage(cMessage *msg) override;
};

Define_Module(Migrator);

void Migrator::initialize(int stage){
    if (stage == 0) {
        system("startLog.sh");//Added for MEC platooning
    }
}

void Migrator::handleMessage(cMessage *msg){
    return;
}
