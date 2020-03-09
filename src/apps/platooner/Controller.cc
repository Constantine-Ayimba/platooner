//
//                           SimuLTE
//
// This file is part of a software released under the license included in file
// "license.pdf". This license can be also found at http://www.ltesimulator.com/
// The above file and the present reference are part of the software itself,
// and cannot be removed from it.
//

#include <cmath>
#include "apps/platooner/Controller.h"


#define round(x) floor((x) + 0.5)

Define_Module(Controller);

double Controller::accParams[10];

double Controller::speedParams[10];
double Controller::spaceParams[10];
double Controller::deltaDirective[9];

std::vector<inet::L3Address> Controller::SendTo;


double Controller::velHistTime[10];
double Controller::velHistVal[10];

double Controller::accHistVal[10];
double Controller::accCalcTime[10];

double Controller::PL_Acc;
double Controller::PL_Vel;

Controller::Controller(){
    ControlData = nullptr;
    stopSimulation = nullptr;
}

Controller::~Controller(){
    cancelAndDelete(ControlData);
    cancelAndDelete(stopSimulation);
}

void Controller::initialize(int stage)
{
    EV << "Controller::initialize: stage " << stage << endl;

    cSimpleModule::initialize(stage);

    if (stage != inet::INITSTAGE_APPLICATION_LAYER)
        return;

    localPort_ = par("localPort");
    destPort_ = par("destPort");

    initTraffic_ = new cMessage("initTraffic");
    initTraffic();
}

void Controller::initTraffic(){
    std::string destAddress = par("destAddress").stringValue();
    cModule* destModule = getModuleByPath(par("destAddress").stringValue());
    if (destModule == NULL)
    {
        // this might happen when users are created dynamically
        EV << simTime() << " Controller::initTraffic - destination " << destAddress << " not found" << endl;

        simtime_t offset = 0.01; // TODO check value
        scheduleAt(simTime()+offset, initTraffic_);
        EV << simTime() << " Controller::initTraffic - the node will retry to initialize traffic in " << offset << " seconds " << endl;
    }
    else
    {

        delete initTraffic_;

        destAddress_ = inet::L3AddressResolver().resolve(par("destAddress").stringValue());
        SendTo.push_back(inet::L3AddressResolver().resolve(par("destAddress").stringValue()));
        socket.setOutputGate(gate("udpOut"));
        socket.bind(localPort_);

        EV << simTime() << " Controller::initTraffic - binding to port: local:" << localPort_ << " , dest: " << destAddress_.str() << ":" << destPort_ << endl;

        // calculating traffic starting time
        simtime_t startTime = par("startTime");

        // TODO maybe un-necessary
        // this conversion is made in order to obtain ms-aligned start time, even in case of random generated ones
        simtime_t offset = (round(SIMTIME_DBL(startTime)*1000)/1000);
        selfSource_ = new cMessage("AllByMyself");
        scheduleAt(simTime()+startTime, selfSource_);
        EV << "\t starting traffic in " << startTime << " seconds " << endl;
    }
}

void Controller::handleMessage(cMessage *msg){
    if (msg->isSelfMessage()){
        if (!strcmp(msg->getName(), "ControlData")){
            sendControlPacket();
        }else if (!strcmp(msg->getName(), "initTraffic")){
            initTraffic();
        }
    }else if (!strcmp(msg->getName(), "CarPack")){
        carPacket* carPack = check_and_cast<carPacket*>(msg);

        carID = carPack->getCarID();

        EV << simTime() << " Controller::handler om: Car with IP: " << destAddress_.str() << " , port - " << destPort_ << " , carID - " << carID << endl;

        double now_U;
        double alpha1 = 1.00 - c1;
        double alpha2 = c1;
        double alpha5 = -(omega*omega);
        double alpha4 = -(c1*omega*(eta + sqrt(eta*eta-1)));
        double alpha3 = -((2*eta-(c1*(eta + sqrt(eta*eta-1))))*omega);
        double acc_ahead = 0.00;double speed_ahead = 0.00;double timeDiff = 0.00;

        double carSpace = carPack->getHowFar();
        double carSpeed = carPack->getCarSpeed();


        if((int)carPack->getRelVel()==0 && (int)carSpace==-1){
            PL_Vel = carSpeed;
            PL_Acc = carPack->getCarAcc();
            now_U = wanted_Speed;
        }else{
            acc_ahead = accHistVal[carID-1];
            speed_ahead = velHistVal[carID-1];
            timeDiff = simTime().dbl()-carPack->getReadTime();
            if(timeDiff>0.00){
                carSpeed = carSpeed + (timeDiff*carPack->getCarAcc());
                speed_ahead = speed_ahead+(acc_ahead*(simTime().dbl()-accCalcTime[carID-1]));
                carSpace = carSpace + ((speed_ahead-carSpeed)*timeDiff);
            }

            now_U = (alpha1*acc_ahead)+(alpha2*PL_Acc)+(alpha3*(carSpeed-speed_ahead))+(alpha4*(carSpeed-PL_Vel))+(alpha5*(platoon_gap-carSpace));



            //if(((now_U*0.1*0.1)+((carSpeed-speed_ahead)*0.1))>carSpace){
            //    now_U = (0 - wanted_Speed)/60;
            //}
        }

        accHistVal[carID] = carPack->getCarAcc();//(carSpeed-velHistVal[carID])/(carPack->getReadTime()-(velHistTime[carID]));
        velHistTime[carID] = carPack->getReadTime();
        velHistVal[carID] = carSpeed;
        spaceParams[carID] = carSpace;
        accCalcTime[carID] = simTime().dbl();
        accParams[carID]= now_U;

        EV << simTime() << " Controller::handler om Car[" << carID << "] @ simTime = " << carPack->getReadTime() << "\n";
        EV << simTime() << " Controller::handler om Car[" << carID << "] acc_ahead = " << acc_ahead << ", speed_ahead = " << speed_ahead << ", carSpeed = " << carSpeed << ", PL_Vel = " << PL_Vel << ", carSpace = " << carSpace <<"\n";
        EV << simTime() << " Controller::handler om Car[" << carID << "] Now_U = " << now_U << "\n";

        //Cascade directives to followers

        for(int k=carID+1;k<SendTo.size();k++){
            acc_ahead = accHistVal[k-1];
            speed_ahead = velHistVal[k-1];
            timeDiff = simTime().dbl()-accCalcTime[k];

            carSpeed = velHistVal[k] + (timeDiff*accHistVal[k]);
            speed_ahead = speed_ahead+(acc_ahead*(simTime().dbl()-accCalcTime[k-1]));
            carSpace = spaceParams[k] + ((speed_ahead-carSpeed)*timeDiff);

            deltaDirective[k-1]=(alpha1*acc_ahead)+(alpha2*PL_Acc)+(alpha3*(carSpeed-speed_ahead))+(alpha4*(carSpeed-PL_Vel))+(alpha5*(platoon_gap-carSpace));

            accHistVal[k] = deltaDirective[k-1];
            accCalcTime[k] = simTime().dbl();
            //velHistTime[k] = simTime().dbl();
            velHistVal[k] = carSpeed;
            spaceParams[k] = carSpace;
            accParams[k] = deltaDirective[k-1];
            //**/
        }

        ControlData = new cMessage("ControlData");
        //vary the time lag from +100 to smaller for uRLLC type communication
        SimTime rounded = SimTime((simTime().dbl() * 1000 + 100), SIMTIME_MS);
        scheduleAt(rounded, ControlData);
    }
}


void Controller::sendControlPacket(){
    controlPacket* packet;
    int CarPos=carID;
    packet = new controlPacket("ctrlPack");
    packet->setCarID(CarPos);
    packet->setCtrlAcc(accParams[CarPos]);
    packet->setReadTime(accCalcTime[CarPos]);
    EV << simTime() << " Controller::sendControlPacket sending acceleration for Car[" << CarPos << "] - value" << accParams[CarPos] <<"\n";
    socket.sendTo(packet, destAddress_, destPort_);
    packet = nullptr;

    for(int j=carID+1;j<SendTo.size();j++){
        packet = new controlPacket("ctrlPack");
        packet->setCarID(j);
        packet->setCtrlAcc(deltaDirective[j-1]);
        packet->setReadTime(accCalcTime[j]);
        EV << simTime() << " Controller::sendControlPacket Cascading to Car[" << j << "] - value" << accParams[j] <<"\n";
        socket.sendTo(packet, SendTo[j], destPort_);
        packet = nullptr;
    }
}
