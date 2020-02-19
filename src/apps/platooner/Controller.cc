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

    if (stage != INITSTAGE_APPLICATION_LAYER)
        return;

    serverPort = par("localPort");

    // set up UDP socket
    socket.setOutputGate(gate("udpOut"));
    socket.bind(serverPort);


    //initTraffic();

    // init statistics collection. round to 0.1 seconds
    //SimTime rounded = SimTime(floor(simTime().dbl() * 1000 + 100), SIMTIME_MS);
    //scheduleAt(rounded, recordData);
    //**/
}

void Controller::handleMessage(cMessage *msg){
    if (msg->isSelfMessage()){
        if (!strcmp(msg->getName(), "ControlData")){
            sendControlPacket();
        }else{
            //initTraffic();
        }
    }else if (!strcmp(msg->getName(), "CarPack")){
        carPacket* carPack = check_and_cast<carPacket*>(msg);

        L3Address destAddress_ = inet::L3AddressResolver().resolve(par("destAddress").stringValue());
        int destPort_ = par("destPort");

        EV << simTime() << " Controller::handler om: Car with IP: " << destAddress_.str() << " , port - " << destPort_ << " , carID - " << carPack->getCarID() << endl;

        double now_U;
        double alpha1 = 1.00 - c1;
        double alpha2 = c1;
        double alpha5 = 0-(omega*omega);
        double alpha4 = -(c1*omega*(eta + sqrt(eta*eta-1)));
        double alpha3 = -(2*eta*omega+alpha4);
        double acc_ahead = 0.00;double speed_ahead = 0.00;

        if((int)carPack->getRelVel()==0 && (int)carPack->getHowFar()==-1){
            PL_Vel  = carPack->getCarSpeed();
            PL_Acc = carPack->getCarAcc();
            //now_U = -(1/head_Time)*(PL_Vel-wanted_Speed+((lambda*head_Time)*PL_Vel));
            now_U = wanted_Speed;
        }else{
            if(accParams.size()>carPack->getCarID()){
                acc_ahead = accHistVal[carPack->getCarID()-1];
                speed_ahead = velHistVal[carPack->getCarID()-1];
            }
            now_U = (alpha1*acc_ahead)+(alpha2*PL_Acc)+(alpha3*carPack->getRelVel())+(alpha4*(carPack->getCarSpeed()-PL_Vel)+(alpha5*(carPack->getHowFar()+platoon_gap)));
        }

        EV << simTime() << " Controller::handler om Car[" << carPack->getCarID() << "], Speed @ " << carPack->getReadTime() << " = " << carPack->getCarSpeed() << ", acceleration directive = " << now_U <<"\n";

        if(accParams.size()>carPack->getCarID()){
            accHistVal[carPack->getCarID()] = (carPack->getCarSpeed()-velHistVal[carPack->getCarID()])/(carPack->getReadTime()-(velHistTime[carPack->getCarID()]));
            velHistVal[carPack->getCarID()] = carPack->getCarSpeed();
            velHistTime[carPack->getCarID()] = carPack->getReadTime();
            accCalcTime[carPack->getCarID()] = simTime().dbl();
        }else{
            accHistVal.push_back(0.00);
            velHistTime.push_back(carPack->getReadTime());
            velHistVal.push_back(carPack->getCarSpeed());
            accCalcTime.push_back(simTime().dbl());
        }


        if(accParams.size()>carPack->getCarID()){
            accParams[carPack->getCarID()]= now_U;//calculate actual acceleration later
            clientAddr[carPack->getCarID()]=destAddress_;
            vclientsPort[carPack->getCarID()]=destPort_;
            sendAt[carPack->getCarID()] = SimTime(floor(simTime().dbl() * 1000 + 100), SIMTIME_MS);
        }else{
            accParams.push_back(now_U);//calculate actual acceleration later
            clientAddr.push_back(destAddress_);
            vclientsPort.push_back(destPort_);
            sendAt.push_back(SimTime(floor(simTime().dbl() * 1000 + 100), SIMTIME_MS));
        }

        ControlData = new cMessage("ControlData");
        //vary the time lag from +100 to smaller for uRLLC type communication
        SimTime rounded = SimTime(floor(simTime().dbl() * 1000 + 100), SIMTIME_MS);
        scheduleAt(rounded, ControlData);
    }
}


void Controller::sendControlPacket(){
    controlPacket* packet;

    for(int CarPos=0;CarPos<sendAt.size();CarPos++){
        if(sendAt[CarPos].dbl()>=simTime().dbl()){
            if((int)accParams[CarPos]!=-1){
                packet = new controlPacket("ctrlPack");
                packet->setCarID(CarPos);
                packet->setCtrlAcc(accParams[CarPos]);
                packet->setReadTime(accCalcTime[CarPos]);
                EV << simTime() << " Controller::sendControlPacket sending accleration for Car[" << CarPos << "] - value" << accParams[CarPos] <<"\n";
                socket.sendTo(packet, clientAddr[CarPos], vclientsPort[CarPos]);
                packet = nullptr;
                accParams[CarPos]= -1.00;
            }
        }
    }
}
