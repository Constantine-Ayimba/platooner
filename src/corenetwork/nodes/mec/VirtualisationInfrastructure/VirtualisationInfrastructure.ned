//
//                           SimuLTE
//
// This file is part of a software released under the license included in file
// "license.pdf". This license can be also found at http://www.ltesimulator.com/
// The above file and the present reference are part of the software itself,
// and cannot be removed from it.
//

//
//	@author	Angelo Buono
//

package lte.corenetwork.nodes.mec.VirtualisationInfrastructure;

import inet.linklayer.ppp.PPPInterface;
import inet.networklayer.common.InterfaceTable;
import inet.networklayer.ipv4.IPv4RoutingTable;
import inet.networklayer.contract.IRoutingTable;
import inet.networklayer.contract.INetworkLayer;
import inet.applications.contract.IUDPApp;
import inet.transportlayer.udp.UDP;
import lte.corenetwork.nodes.mec.VirtualisationInfrastructure.VirtualisationManager;
import inet.applications.contract.IPingApp;

// 
//# VirtualisationInfrastructure
//


//import lte.apps.mec.meQ.Delay;
import lte.apps.mec.meQ.Queue;
import lte.apps.mec.meQ.Source;
import lte.apps.mec.meQ.Sink;

module VirtualisationInfrastructure
{
    parameters:
        @networkNode();

        //# Network Layer specs
        string networkLayerType = default("IPv4NetworkLayer");
        string routingTableType = default("IPv4RoutingTable");
        *.interfaceTableModule = default(absPath(".interfaceTable"));
        *.routingTableModule = default(routingTableType != "" ? absPath(".routingTable") : "");

		//For Queue
        int capacity = default(-1);    // negative capacity means unlimited queue
        bool fifo = default(true);     // whether the module works as a queue (fifo=true) or a stack (fifo=false)
        volatile double serviceTime @unit(s) = default(exponential(1ms));
        volatile double interArrivalTime @unit(s) = default(0.001s);

    gates:

        inout ppp[];				// connection with GtpEndpoint and local/externa networks
        output meAppOut[];			// connection to the ME App input gate
        input meAppIn[];			// connection to the ME App output gate

    submodules:

        interfaceTable: InterfaceTable {
            @display("p=61.344,74.976;is=s");
        }

        // TODO: should not include a routing table
        // routing table
        routingTable: <routingTableType> like IRoutingTable if routingTableType != "" {
            parameters:
                @display("p=61.344,124.96;is=s");
        }

        //#
        //# ppp modules
        //#
        pppIf[sizeof(ppp)]: PPPInterface {
            @display("p=252,473");
        }

        //#
        //# Network layer module
        //#
        networkLayer: <networkLayerType> like INetworkLayer {
            parameters:
                @display("p=252,319;q=queue");
        }

        //#
        //# Transport layer modules and corresponding application modules
        //#
		// =============== UDP ============== //
        virtualisationManager: VirtualisationManager {
            @display("p=252,124,row");
        }

        udp: UDP {
            @display("p=252,229");
        }

        //#
        //# Resource Manager module
        //#
        resourceManager: ResourceManager {
            @display("p=430,124,row");
        }
        extSource: Source {
            parameters:
                @display("p=108,229");
                interArrivalTime = default(uniform(3ms,10ms));
        }
        extSink: Sink {
            @display("p=108,330");
        }
        procQ: Queue {
            parameters:
                @display("p=180,274");
                serviceTime = default(0.001s);
                fifo = default(true); //whether the module works as a queue (fifo=true) or a stack (fifo=false)
                capacity = default(-1); //negative capacity means unlimited queue             
        }
    connections allowunconnected:

        //#
        //# PPP interface to network layer connections
        //# 
        for i=0..sizeof(ppp)-1 {
            pppIf[i].phys <--> ppp++;
            pppIf[i].upperLayerOut --> networkLayer.ifIn++;
            pppIf[i].upperLayerIn <-- networkLayer.ifOut++;
        }

        //# 
        //# Transport layer to network layer connections
        //#

        udp.ipOut --> networkLayer.transportIn++;
        //udp.ipIn <-- networkLayer.transportOut++;
        procQ.in++ <-- networkLayer.transportOut++;
        procQ.out++ --> udp.ipIn;

        extSource.out --> procQ.in++;

        extSink.in++ <-- procQ.out++;

        //# 
        //# VirtualisationManager to transport layer connections
        //#
        virtualisationManager.udpIn <-- udp.appOut++;

        //virtualisationManager.udpIn <-- procQ.out++;
        //udp.appOut++ --> procQ.in++;

        virtualisationManager.udpOut --> udp.appIn++;

        //# 
        //# VirtualisationManager to ResourceManager connections
        //#
        virtualisationManager.resourceManagerIn <-- resourceManager.virtualisationManagerOut;
        virtualisationManager.resourceManagerOut --> resourceManager.virtualisationManagerIn;

}
