//
//                           SimuLTE
//
// This file is part of a software released under the license included in file
// "license.pdf". This license can be also found at http://www.ltesimulator.com/
// The above file and the present reference are part of the software itself,
// and cannot be removed from it.
//



//
// Packet used by the ~VoPSender and ~VoIPReceiver modules.
//
cplusplus {{
#include "corenetwork/nodes/mec/MEPlatform/MEAppPacket_m.h"
}}
packet MEAppPacket;

packet UEcarPacket extends MEAppPacket
{  
	//meaningfull for INFO_UEAPP type  -> used by the MEWarningAlertService
    int ueOmnetID; 
    simtime_t timestamp;
    simtime_t arrivalTime;
    unsigned int IDframe;
    unsigned int platoonID;
    unsigned int CarID;
    unsigned int LastLate;
    double LastDelay;
    double CarSpeed;
    double CarAcc;
    double HowFar;
    double RelVel; 
    double ReadTime;
    double PosX;
    double PosY;
    bool Expedite;
}
