// 
//                           SimuLTE
// 
// This file is part of a software released under the license included in file
// "license.pdf". This license can be also found at http://www.ltesimulator.com/
// The above file and the present reference are part of the software itself, 
// and cannot be removed from it.
// 

package lte.apps.mec.MEController;

import lte.corenetwork.nodes.mec.MEPlatform.IMEApp;

simple MEControllerApp like IMEApp
{
    parameters:
        @display("i=block/app;is=s");
        
        double ram @unit("B") = default(10MB);
        double disk @unit("B") = default(0.1GB);
        double cpu = default(0.001);
        
               
        string ueSimbolicAddress; 		// i.e. UE[x] or car[x]
        string meHostSimbolicAddress;	// i.e meHost.virtualisationInfrastructure        
        volatile double MecHostDelay @unit("s") = default(0s); // Added for MEC-Host enabled platooning
        volatile double MigrationDelay @unit("s") = default(uniform(0s, 0s)); // Added for MEC-Host enabled platooning            
        int packetSize = default(10);        
        string interfaceTableModule = default("");
        @signal[upLatency];
        @statistic[upLatency](title="Latency in upstream packets"; unit="s"; source="upLatency"; record=timeavg,mean,vector,sum);
    gates:
        input virtualisationInfrastructureIn;
        output virtualisationInfrastructureOut;
        
        input mePlatformIn;
        output mePlatformOut;
}
