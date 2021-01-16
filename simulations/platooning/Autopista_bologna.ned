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

import inet.common.scenario.ScenarioManager;


//mec
import lte.corenetwork.nodes.mec.MEHost;
import lte.corenetwork.nodes.mec.VirtualisationInfrastructure.VirtualisationInfrastructure;
import lte.corenetwork.nodes.mec.MEPlatform.MEPlatform;

network Autopista_bologna
{
    parameters:
        double playgroundSizeX @unit(m); // x size of the area the nodes are in (in meters)
        double playgroundSizeY @unit(m); // y size of the area the nodes are in (in meters)
        double playgroundSizeZ @unit(m); // z size of the area the nodes are in (in meters)
        @display("bgb=2806.368,2990.944");

    submodules:

        routingRecorder: RoutingTableRecorder {
            @display("p=299.09998,2321.0159;is=s");
        }
        configurator: IPv4NetworkConfigurator {
            @display("p=175.47198,2321.0159");
            config = xmldoc("net_routing_fits_starts.xml");
        }
        //# Veins manager module
        veinsManager: VeinsInetManager {
            parameters:
                @display("p=534.39197,2321.0159;is=s");
        }
        scenarioManager: ScenarioManager {
            script = xmldoc("scenario_bolognaise.xml");
            @display("p=885.33594,2328.992");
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
                @display("p=761.70795,2321.0159;i=misc/globe;is=s");
        }

        //# LTE modules
        channelControl: LteChannelControl {
            @display("p=79.759995,2321.0159;is=s");
        }
        binder: LteBinder {
            @display("p=406.77597,2321.0159;is=s");
        }
        server: StandardHost {
            @display("p=1678.9479,426.71597;is=vs;i=device/server");
        }
        router: Router {
            @display("p=1670.9719,634.092;i=device/smallrouter;is=vs");
        }

        router7: Router {
            @display("p=1503.476,677.95996;i=device/smallrouter;is=vs");
        }

        pgw: PgwStandardSimplified {
            nodeType = "PGW";
            @display("p=1463,918;is=s");
        }
        eNodeB1: lte.simulations.platooning.eNodeBEdge {
            @display("p=1395,1045");
        }
        eNodeB2: lte.simulations.platooning.eNodeBEdge {
            @display("p=167.49599,777.66");
        }

        plexe: PlexeManager {
            @display("p=638.07996,2321.0159;is=s");
        }
		 //# MEC module
        meHost1: MEHost {
            @display("p=1328.0039,1288.1239;is=vs");
        }
        meHost2: MEHost {
            @display("p=167.49599,486.53598;is=vs");
        }
        router2: Router {
            @display("p=127.61599,486.53598;i=device/smallrouter;is=vs");
        }

        router1: Router {
            @display("p=1527.4039,1288.1239;i=device/smallrouter;is=vs");
        }

        eNodeB3: lte.simulations.platooning.eNodeBEdge {
            @display("p=2596.1877,331.00397");
        }
        eNodeB4: lte.simulations.platooning.eNodeBEdge {
            @display("p=486.53598,1774.6599");
        }
        eNodeB5: lte.simulations.platooning.eNodeBEdge {
            @display("p=2488.512,1647.044");
        }
        eNodeB6: lte.simulations.platooning.eNodeBEdge {
            @display("p=1328.0039,127.61599");
        }
        meHost3: MEHost {
            @display("p=2640.056,127.61599;is=vs");
        }
        router3: Router {
            @display("p=2368.8718,127.61599;i=device/smallrouter;is=vs");
        }

        meHost4: MEHost {
            @display("p=227.316,1774.6599;is=vs");
        }
        router4: Router {
            @display("p=251.24399,1874.3599;i=device/smallrouter;is=vs");
        }

        router5: Router {
            @display("p=2428.692,1774.6599;i=device/smallrouter;is=vs");
        }

        meHost5: MEHost {
            @display("p=2488.512,1834.4799;is=vs");
        }
        router6: Router {
            @display("p=1144.5559,67.796;i=device/smallrouter;is=vs");
        }

        meHost6: MEHost {
            @display("p=1503.476,67.796;is=vs");
        }

        router8: Router {
            @display("p=1304.0759,930;i=device/smallrouter;is=vs");
        }

    connections allowunconnected:

        server.pppg++ <--> Eth10G <--> router.pppg++;
        router.pppg++ <--> Eth10G <--> pgw.filterGate;
        router.pppg++ <--> Eth10G <--> router7.pppg++;
        router7.pppg++ <--> Eth10G <--> pgw.pppg++;

        eNodeB1.ppp <--> Eth10G <--> pgw.pppg++;
        eNodeB2.ppp <--> Eth10G { @display("ls=white"); } <--> pgw.pppg++;
        eNodeB3.ppp <--> Eth10G { @display("ls=white"); } <--> pgw.pppg++;
        eNodeB4.ppp <--> Eth10G { @display("ls=white"); } <--> pgw.pppg++;
        eNodeB5.ppp <--> Eth10G { @display("ls=white"); } <--> pgw.pppg++;
        eNodeB6.ppp <--> Eth10G { @display("ls=white"); } <--> pgw.pppg++;

        //# X2 connections
        eNodeB1.x2++ <--> Eth10G { @display("ls=white"); } <--> eNodeB2.x2++;
        eNodeB1.x2++ <--> Eth10G { @display("ls=white"); } <--> eNodeB3.x2++;
        eNodeB1.x2++ <--> Eth10G { @display("ls=white"); } <--> eNodeB4.x2++;
        eNodeB1.x2++ <--> Eth10G { @display("ls=white"); } <--> eNodeB5.x2++;
        eNodeB1.x2++ <--> Eth10G { @display("ls=white"); } <--> eNodeB6.x2++;

        eNodeB2.x2++ <--> Eth10G { @display("ls=white"); } <--> eNodeB4.x2++;
        eNodeB2.x2++ <--> Eth10G { @display("ls=white"); } <--> eNodeB6.x2++;

        eNodeB4.x2++ <--> Eth10G { @display("ls=white"); } <--> eNodeB5.x2++;
        eNodeB3.x2++ <--> Eth10G { @display("ls=white"); } <--> eNodeB5.x2++;
        eNodeB6.x2++ <--> Eth10G { @display("ls=white"); } <--> eNodeB3.x2++;

        //# Re-routing connections
        eNodeB1.eth_reroute++ <--> Eth10G <--> router8.pppg++;
        eNodeB2.eth_reroute++ <--> Eth10G { @display("ls=white"); } <--> router8.pppg++;
        eNodeB3.eth_reroute++ <--> Eth10G { @display("ls=white"); } <--> router8.pppg++;
        eNodeB4.eth_reroute++ <--> Eth10G { @display("ls=white"); } <--> router8.pppg++;
        eNodeB5.eth_reroute++ <--> Eth10G { @display("ls=white"); } <--> router8.pppg++;
        eNodeB6.eth_reroute++ <--> Eth10G { @display("ls=white"); } <--> router8.pppg++;



        router1.pppg++ <--> Eth10G <--> meHost1.ppp++;
        router1.pppg++ <--> Eth10G <--> eNodeB1.x2++;

        router2.pppg++ <--> Eth10G <--> meHost2.ppp++;
        router2.pppg++ <--> Eth10G <--> eNodeB2.x2++;

        router3.pppg++ <--> Eth10G <--> meHost3.ppp++;
        router3.pppg++ <--> Eth10G <--> eNodeB3.x2++;

        router4.pppg++ <--> Eth10G <--> meHost4.ppp++;
        router4.pppg++ <--> Eth10G <--> eNodeB4.x2++;

        router5.pppg++ <--> Eth10G <--> meHost5.ppp++;
        router5.pppg++ <--> Eth10G <--> eNodeB5.x2++;

        router6.pppg++ <--> Eth10G <--> meHost6.ppp++;
        router6.pppg++ <--> Eth10G <--> eNodeB6.x2++;

        meHost1.pppENB++ <--> Eth10G <--> eNodeB1.pppMEHost;
        meHost2.pppENB++ <--> Eth10G <--> eNodeB2.pppMEHost;
        meHost3.pppENB++ <--> Eth10G <--> eNodeB3.pppMEHost;
        meHost4.pppENB++ <--> Eth10G <--> eNodeB4.pppMEHost;
        meHost5.pppENB++ <--> Eth10G <--> eNodeB5.pppMEHost;
        meHost6.pppENB++ <--> Eth10G <--> eNodeB6.pppMEHost;
}
