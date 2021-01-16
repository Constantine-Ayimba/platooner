// 
//                           SimuLTE
// 
// This file is part of a software released under the license included in file
// "license.pdf". This license can be also found at http://www.ltesimulator.com/
// The above file and the present reference are part of the software itself, 
// and cannot be removed from it.
//
package lte.simulations.platooning;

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
import lte.corenetwork.nodes.Ue;
import lte.simulations.platooning.*;
import lte.corenetwork.nodes.eNodeB;
import lte.apps.mec.MEController.Migrator;

//mec
import lte.corenetwork.nodes.mec.MEHost;
import lte.corenetwork.nodes.mec.VirtualisationInfrastructure.VirtualisationInfrastructure;
import lte.corenetwork.nodes.mec.MEPlatform.MEPlatform;

network Autopista_3nodes
{
    parameters:
        double playgroundSizeX @unit(m); // x size of the area the nodes are in (in meters)
        double playgroundSizeY @unit(m); // y size of the area the nodes are in (in meters)
        double playgroundSizeZ @unit(m); // z size of the area the nodes are in (in meters)
        @display("bgb=1065.128,639.834");

    submodules:

        routingRecorder: RoutingTableRecorder {
            @display("p=610.66626,593.295;is=s");
        }
        configurator: IPv4NetworkConfigurator {
            @display("p=669.46124,593.295");
            config = xmldoc("net_routing_3nodes.xml");
        }
        //# Veins manager module
        veinsManager: VeinsInetManager {
            parameters:
                @display("p=811.10376,593.295");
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
                @display("p=972.79,594.6312;i=misc/globe");
        }

        IlikeItMovinMovin: Migrator {
            @display("p=380.83124,593.295");
        }

        //# LTE modules
        channelControl: LteChannelControl {
            @display("p=461.00626,593.295;is=s");
        }
        binder: LteBinder {
            @display("p=740.2825,593.295;is=s");
        }
        server: StandardHost {
            @display("p=502.43,259.2325;is=s;i=device/server");
        }
        router: Router {
            @display("p=502.43,292.63876;i=device/smallrouter;is=vs");
        }

        router2: Router {
            @display("p=350.0975,292.63876;i=device/smallrouter;is=vs");
        }

        pgw: PgwStandardSimplified {
            nodeType = "PGW";
            @display("p=419.5825,244.53375;is=s");
        }
        eNodeB1: lte.simulations.platooning.eNodeBEdge {
            @display("p=728.2562,169.70375;is=l");
        }
        eNodeB2: lte.simulations.platooning.eNodeBEdge {
            @display("p=105.56375,169.70375;is=l");
        }

        plexe: PlexeManager {
            @display("p=881.925,593.295");
        }
		 //# MEC module
        meHost1: MEHost {
            @display("p=728.2562,90.865;is=vs");
        }
        meHost2: MEHost {
            @display("p=105.56375,90.865;is=vs");
        }
        router3: Router {
            @display("p=217.80875,90.865;i=device/smallrouter;is=vs");
        }

        router4: Router {
            @display("p=641.4,90.865;i=device/smallrouter;is=vs");
        }

        eNodeB3: lte.simulations.platooning.eNodeBEdge {
            @display("p=419.5825,169.70375;is=l");
        }

        meHost3: MEHost {
            @display("p=502.43,116.253746;is=vs");
        }
        router5: Router {
            @display("p=339.4075,116.253746;i=device/smallrouter;is=vs");
        }

        //eNodeB4: lte.corenetwork.nodes.eNodeB {
        //    @display("p=771.01624,235.18;is=l");
        //}

        //meHost4: MEHost {
        //    @display("p=771.01624,164.35875;is=s");
        //}
        //router6: Router {
        //    @display("p=700.195,164.35875;i=device/smallrouter;is=s");
        ///}

    connections allowunconnected:

        server.pppg++ <--> Eth10G <--> router.pppg++;
        router.pppg++ <--> Eth10G <--> pgw.filterGate;
        router.pppg++ <--> Eth10G <--> router2.pppg++;
        router2.pppg++ <--> Eth10G <--> pgw.pppg++;

        eNodeB1.ppp <--> Eth10G <--> pgw.pppg++;
        eNodeB2.ppp <--> Eth10G <--> pgw.pppg++;
        eNodeB3.ppp <--> Eth10G <--> pgw.pppg++;
        //eNodeB4.ppp <--> Eth10G <--> pgw.pppg++;

        //# X2 connections
        eNodeB1.x2++ <--> Eth10G <--> eNodeB2.x2++;
        eNodeB2.x2++ <--> Eth10G <--> eNodeB3.x2++;
        eNodeB3.x2++ <--> Eth10G <--> eNodeB1.x2++;
        //eNodeB4.x2++ <--> Eth10G <--> eNodeB1.x2++;



        router3.pppg++ <--> Eth10G <--> meHost2.ppp++;
        router3.pppg++ <--> Eth10G <--> eNodeB2.x2++;

        router4.pppg++ <--> Eth10G <--> meHost1.ppp++;
        router4.pppg++ <--> Eth10G <--> eNodeB1.x2++;

        router5.pppg++ <--> Eth10G <--> meHost3.ppp++;
        router5.pppg++ <--> Eth10G <--> eNodeB3.x2++;

        //router6.pppg++ <--> Eth10G <--> meHost4.ppp++;
        //router6.pppg++ <--> Eth10G <--> eNodeB4.x2++;

        meHost1.pppENB++ <--> Eth10G <--> eNodeB1.pppMEHost;
        meHost2.pppENB++ <--> Eth10G <--> eNodeB2.pppMEHost;
        meHost3.pppENB++ <--> Eth10G <--> eNodeB3.pppMEHost;
        //meHost4.pppENB++ <--> Eth10G <--> eNodeB4.pppMEHost;
        
}
