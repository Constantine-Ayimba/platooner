// 
//                           SimuLTE
// 
// This file is part of a software released under the license included in file
// "license.pdf". This license can be also found at http://www.ltesimulator.com/
// The above file and the present reference are part of the software itself, 
// and cannot be removed from it.
// 

package lte.apps.mec.UEPlatooner;

import inet.applications.contract.IUDPApp;
//import lte.car2x.plexe.apps.BaseApp;

simple UEPlatooner like IUDPApp
{
    parameters:
        //connection infos
        int localPort = default(4000);
        int destPort = default(4000);
        string destAddress;
        int packetSize = default(10);
        
        //resource required infos
        int requiredRam @unit("B") = default(10MB);
        int requiredDisk @unit("B") = default(100MB);
        double requiredCpu = default(0.01);
        double platoon_gap = default(5.0);
        
        //autoscheduling infos
        double period @unit("s") = default(0.1s);
        volatile double startTime @unit("s") = uniform(0us,5us); 
        double stopTime @unit("s") = default(120s);
        
        double maxAcceleration = default(2.5);
		double maxDecceleration = default(9.0);
        @signal[downLatency];
        @statistic[downLatency](title="Latency in downstream packets"; unit="s"; source="downLatency"; record=timeavg,mean,vector,sum);
        @signal[packetReady];
        @statistic[packetReady](title="Flag indicating packet ready to transmit"; unit="s"; source="packetReady"; record=timeavg,mean,vector,sum);
        @signal[CarParketSentID];
        @statistic[CarParketSentID](title="ID of packet containing vehicle params"; unit="s"; source="CarParketSentID"; record=timeavg,mean,vector,sum);
        @signal[CarParketRcvdID];
        @statistic[CarParketRcvdID](title="Echo of carpacket from controller"; unit="s"; source="CarParketRcvdID"; record=timeavg,mean,vector,sum);
        @signal[RealRTT];
        @statistic[RealRTT](title="RTT calculated straight from packet"; unit="s"; source="RealRTT"; record=timeavg,mean,vector,sum);
        string interfaceTableModule;
        @display("i=block/source");
    gates:
        output udpOut;
        input udpIn;
}
