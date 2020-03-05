// 
//                           SimuLTE
// 
// This file is part of a software released under the license included in file
// "license.pdf". This license can be also found at http://www.ltesimulator.com/
// The above file and the present reference are part of the software itself, 
// and cannot be removed from it.
//
package lte.simulations.platooner;

import inet.networklayer.configurator.ipv4.IPv4NetworkConfigurator;
import inet.networklayer.ipv4.RoutingTableRecorder;
import inet.node.inet.AdhocHost;
import inet.node.inet.Router;
import inet.node.inet.StandardHost;
import inet.node.ethernet.Eth10G;

import org.car2x.veins.base.modules.BaseWorldUtility;
import org.car2x.veins.subprojects.veins_inet.VeinsInetManager;
import org.car2x.veins.base.connectionManager.ConnectionManager;


import lte.platooner.PlexeManager;
import lte.world.radio.LteChannelControl;
import lte.epc.PgwStandardSimplified;
import lte.corenetwork.binder.LteBinder;
import lte.corenetwork.nodes.eNodeB;
import lte.corenetwork.nodes.Ue;
import lte.simulations.platooner.*;


network Autopista
{
    parameters:
        double playgroundSizeX @unit(m); // x size of the area the nodes are in (in meters)
        double playgroundSizeY @unit(m); // y size of the area the nodes are in (in meters)
        double playgroundSizeZ @unit(m); // z size of the area the nodes are in (in meters)
        @display("bgb=1065.128,639.834");

    submodules:

        routingRecorder: RoutingTableRecorder {
            @display("p=50,75;is=s");
        }
        configurator: IPv4NetworkConfigurator {
            @display("p=50,125");
            config = xmldoc("net_routing.xml");
        }
        //# Veins manager module
        veinsManager: VeinsInetManager {
            parameters:
                @display("p=51,241");
        }
        //manager: TraCIScenarioManagerForker {
        //   parameters:
        //        @display("p=512,128");
        //}
        //connectionManager: ConnectionManager {
        //   parameters:
        //        @display("p=150,0;i=abstract/multicast");
        //}
        world: BaseWorldUtility {
            parameters:
                playgroundSizeX = playgroundSizeX;
                playgroundSizeY = playgroundSizeY;
                playgroundSizeZ = playgroundSizeZ;
                @display("p=50,377;i=misc/globe");
        }

        //# LTE modules
        channelControl: LteChannelControl {
            @display("p=49,25;is=s");
        }
        binder: LteBinder {
            @display("p=50,175;is=s");
        }
        server: StandardHost {
            @display("p=642.358,254.924;is=n;i=device/server");
        }
        router: Router {
            @display("p=689.052,179.204;i=device/smallrouter");
        }
        router2: Router {
            @display("p=523.81,173.7125;i=device/smallrouter;is=s");
        }
        pgw: PgwStandardSimplified {
            nodeType = "PGW";
            @display("p=511.11,225.898;is=l");
        }
        edgeCompute: StandardHost {
            @display("p=459.368,174.156;i=device/server;is=s");
        }
        eNodeB1: eNodeB {
            @display("p=542.66,74.458;is=vl");
        }
        eNodeB2: eNodeB {
            @display("p=148.916,225.898;is=vl");
        }

        //pgw1: PgwEdgeSimplified {
        //    nodeType = "PGW";
        //    @display("p=462,400;is=l");
        //}
        eNodeB3: eNodeB {
            @display("p=512.372,397.53;is=vl");
        }
        eNodeB4: eNodeB {
            @display("p=887.186,225.898;is=vl");
        }
        plexe: PlexeManager {
            @display("p=51,304");
        }


    connections allowunconnected:

        server.pppg++ <--> Eth10G <--> router.pppg++;
        router.pppg++ <--> Eth10G <--> pgw.filterGate;


        edgeCompute.ethg++ <--> Eth10G <--> router2.ethg++;

        router2.pppg++ <--> Eth10G <--> pgw.pppg++;
        router2.pppg++ <--> Eth10G <--> eNodeB1.ppp;
        //router.pppg++ <--> Eth10G <--> pgw1.filterGate;

        //eNodeB1.ethg++ <--> Eth10G <--> router2.pppg++;

        //eNodeB3.ethg++ <--> Eth10G <--> router2.pppg++;
        //router2.pppg++ <--> Eth10G <--> 

        //pgw1.ethg++ <--> Eth10G <--> edgeCompute2.ethg++;
        //pgw.pppg++ <--> Eth10G <--> eNodeB1.ppp;



        pgw.pppg++ <--> Eth10G <--> eNodeB2.ppp;
        pgw.pppg++ <--> Eth10G <--> eNodeB3.ppp;
        pgw.pppg++ <--> Eth10G <--> eNodeB4.ppp;

        //pgw1.pppg++ <--> Eth10G <--> eNodeB3.ppp;
        //pgw1.pppg++ <--> Eth10G <--> eNodeB4.ppp;

        //# X2 connections
        eNodeB1.x2++ <--> Eth10G <--> eNodeB2.x2++;
        eNodeB2.x2++ <--> Eth10G <--> eNodeB3.x2++;
        eNodeB3.x2++ <--> Eth10G <--> eNodeB4.x2++;
        eNodeB4.x2++ <--> Eth10G <--> eNodeB1.x2++;

}

