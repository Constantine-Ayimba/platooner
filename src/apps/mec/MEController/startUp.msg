cplusplus {{
#include "corenetwork/nodes/mec/MEPlatform/MEAppPacket_m.h"
}}
packet MEAppPacket;

packet startUp extends MEAppPacket{      
	string ueSimbolicAddress;
    string meHostSimbolicAddress;
}