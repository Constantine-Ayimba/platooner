//
//                           SimuLTE
//
// This file is part of a software released under the license included in file
// "license.pdf". This license can be also found at http://www.ltesimulator.com/
// The above file and the present reference are part of the software itself,
// and cannot be removed from it.
//


cplusplus {{
#include "corenetwork/nodes/mec/MEPlatform/MEAppPacket_m.h"
}}
packet MEAppPacket;

packet MEcontrolPacket extends MEAppPacket
{  
    simtime_t timestamp;
    simtime_t arrivalTime;    
    unsigned int platoonID;
    unsigned int CarID;
    long FrameID;    
    double CtrlAcc;
    double CreatedTime;
    double ReadTime;
    bool Coalese;
}
