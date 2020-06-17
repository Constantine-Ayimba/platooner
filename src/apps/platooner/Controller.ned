// 
//                           SimuLTE
// 
// This file is part of a software released under the license included in file
// "license.pdf". This license can be also found at http://www.ltesimulator.com/
// The above file and the present reference are part of the software itself, 
// and cannot be removed from it.
// 

package lte.apps.platooner;

import inet.applications.contract.IUDPApp;
//import lte.car2x.plexe.apps.BaseApp;

simple Controller like IUDPApp
{
    parameters:
        int localPort = default(-1);
        int destPort = default(3000);
        string destAddress;
        int PacketSize = default(40);        
        double startTime @unit("s") = default(0s);
        
        @signal[up_delays];
        @statistic[up_delays](title="Time difference between packet generation and reception in server"; unit="s"; source="up_delays"; record=timeavg,mean,vector);

        @display("i=block/source");
    gates:
        output udpOut;
        input udpIn;
}
