// 
//                           SimuLTE
// 
// This file is part of a software released under the license included in file
// "license.pdf". This license can be also found at http://www.ltesimulator.com/
// The above file and the present reference are part of the software itself, 
// and cannot be removed from it.
// 

package lte.corenetwork.nodes.mec.MEPlatform.ControllerService;

import lte.corenetwork.nodes.mec.MEPlatform.IMEService;

simple ControllerService like IMEService
{
    parameters:
        int PacketSize = default(40);        
        double startTime @unit("s") = default(0s);
        
        //For QT
        int capacity = default(-1);    // negative capacity means unlimited queue
        bool fifo = default(true);     // whether the module works as a queue (fifo=true) or a stack (fifo=false)
        volatile double serviceTime @unit(s) = default(0.001s);

		string platoonLogFile = default("MecPlatoonLog");
		double c1=default(0.5);
		double eta=default(1.0);//damping ratio
		double omega = default(0.2);//controller bandwidth
		double platoon_gap = default(5.0);
		double psi_sensitivity = default(0.3);
		double platoon_AltGap = default(10.0);
		double head_Time = default(1.5);
		int num_vehicles = default(10);
		int platoon_partition = default(10);
		double lambda = default(0.1);
		double wanted_Speed = default(30.0);
		double maxAcceleration = default(2.5);
		double maxDecceleration = default(9.0);
		double StartSafetyCheckAt = default(num_vehicles*2.0);
        @display("i=block/source");
        @signal[LeadSpeed];
        @statistic[LeadSpeed](title="Speed of leader"; unit="mps"; source="LeadSpeed"; record=timeavg,mean,vector,sum);
        @signal[eRTT];
        @statistic[eRTT](title="Filtered Empirical Round Trip Time"; unit="s"; source="eRTT"; record=timeavg,mean,vector,sum);
        @signal[RawRTT];
        @statistic[RawRTT](title="Empirical Round Trip Time"; unit="s"; source="RawRTT"; record=timeavg,mean,vector,sum);
        
        @signal[spaceForce];
        @statistic[spaceForce](title="Normalised spacing between cars"; unit="m"; source="spaceForce"; record=timeavg,mean,vector,sum);
        @signal[spaceMean];
        @statistic[spaceMean](title="Normalised spacing between cars"; unit="m"; source="spaceMean"; record=timeavg,mean,vector,sum);
        
        @signal[LeadAcc];
        @statistic[LeadAcc](title="Leader Acceleration"; unit="mpss"; source="LeadAcc"; record=timeavg,mean,vector,sum);
        @signal[FFSpeed];
        @statistic[FFSpeed](title="Speed of first Follower"; unit="mps"; source="FFSpeed"; record=timeavg,mean,vector,sum);
        @signal[FFSpace];
        @statistic[FFSpace](title="Space between leader and First Follower"; unit="m"; source="FFSpace"; record=timeavg,mean,vector,sum);
        @signal[MidSpace];
        @statistic[MidSpace](title="Space in platoon mid region"; unit="m"; source="MidSpace"; record=timeavg,mean,vector,sum);
        @signal[FourSpace];
        @statistic[FourSpace](title="4th Space in platoon"; unit="m"; source="FourSpace"; record=timeavg,mean,vector,sum);
        @signal[SixSpace];
        @statistic[SixSpace](title="6th Space in platoon"; unit="m"; source="SixSpace"; record=timeavg,mean,vector,sum);
        @signal[CtrlTime];
        @statistic[CtrlTime](title="Controller processing delay"; unit="s"; source="CtrlTime"; record=timeavg,mean,vector,sum);
        
        @signal[LastDelay];
        @statistic[LastDelay](title="Time from car packet generation to directive received"; unit="s"; source="LastDelay"; record=timeavg,mean,vector,sum);
        
        @signal[FourSpeed];
        @statistic[FourSpeed](title="Speed of 4th vehicle in platoon"; unit="mps"; source="FourSpeed"; record=timeavg,mean,vector,sum);
        @signal[SixSpeed];
        @statistic[SixSpeed](title="Speed of 6th vehicle in platoon"; unit="mps"; source="SixSpeed"; record=timeavg,mean,vector,sum);
        @signal[MidSpeed];
        @statistic[MidSpeed](title="Speed of 8th vehicle in platoon"; unit="mps"; source="MidSpeed"; record=timeavg,mean,vector,sum);
    gates:
        input meAppIn[];
        output meAppOut[];
        output Qout;
}
