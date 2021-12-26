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

network Autopista_todo_recto
{
    parameters:
        double playgroundSizeX @unit(m); // x size of the area the nodes are in (in meters)
        double playgroundSizeY @unit(m); // y size of the area the nodes are in (in meters)
        double playgroundSizeZ @unit(m); // z size of the area the nodes are in (in meters)
        @display("bgb=1065.128,639.834");

    submodules:

        routingRecorder: RoutingTableRecorder {
            @display("p=448.98,593.295;is=s");
        }
        configurator: IPv4NetworkConfigurator {
            @display("p=602.64874,593.295");
            config = xmldoc("net_routing_todo_recto.xml");
        }
        //# Veins manager module
        veinsManager: VeinsInetManager {
            parameters:
                @display("p=780.37,593.295;is=s");
        }
        scenarioManager: ScenarioManager {
            //script = xmldoc("scenario2.xml");
            @display("p=124.27125,593.295");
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

        //# LTE modules
        channelControl: LteChannelControl {
            @display("p=283.285,593.295;is=s");
        }
        binder: LteBinder {
            @display("p=689.505,593.295;is=s");
        }
        server: StandardHost {
            @display("p=637.39124,113.58125;is=s;i=device/server");
        }
        router: Router {
            @display("p=577.26,113.58125;i=device/smallrouter;is=vs");
        }

        router4: Router {
            @display("p=577.26,72.1575;i=device/smallrouter;is=vs");
        }

        pgw: PgwStandardSimplified {
            nodeType = "PGW";
            @display("p=482.38626,113.58125;is=s");
        }
        eNodeB2: lte.simulations.platooning.eNodeBEdge {
            @display("p=350.0975,277.94;is=l");
        }
        eNodeB1: lte.simulations.platooning.eNodeBEdge {
            @display("p=81.51125,277.94;is=l");
        }

        plexe: PlexeManager {
            @display("p=881.925,593.295;is=s");
        }
		 //# MEC module
        meHost1: MEHost {
            @display("p=228.49875,113.58125;is=vs");
        }
        router1: Router {
            @display("p=228.49875,179.0575;i=device/smallrouter;is=vs");
        }

        eNodeB3: lte.simulations.platooning.eNodeBEdge {
            @display("p=864.5538,277.94;is=l");
        }

        router3: Router {
            @display("p=714.89374,179.0575;i=device/smallrouter;is=vs");
        }

        router2: Router {
            @display("p=485.05875,179.0575;i=device/smallrouter;is=vs");
        }


        router5: Router {
            @display("p=81.51125,211.1275;i=device/smallrouter;is=vs");
        }

        router6: Router {
            @display("p=350.0975,211.1275;i=device/smallrouter;is=vs");
        }

        router7: Router {
            @display("p=864.5538,211.1275;i=device/smallrouter;is=vs");
        }

        router8: Router {
            @display("p=320.7,113.58125;i=device/smallrouter;is=vs");
        }

    connections allowunconnected:

        server.pppg++ <--> Eth10G <--> router.pppg++;
        router.pppg++ <--> Eth10G <--> pgw.filterGate;
        router.pppg++ <--> Eth10G <--> router4.pppg++;
        router4.pppg++ <--> Eth10G <--> pgw.pppg++;

        //eNodeB2.ppp <--> Eth10G <--> pgw.pppg++;
        //# X2 connections
        eNodeB1.x2++ <--> Eth10G <--> eNodeB2.x2++;
        router1.pppg++ <--> Eth10G <--> meHost1.pppENB++;
        router1.pppg++ <--> Eth10G <--> eNodeB2.pppMEHost;
        router6.pppg++ <--> Eth10G <--> eNodeB2.ppp;
        router6.pppg++ <--> Eth10G <--> router1.pppg++;
        router1.pppg++ <--> Eth10G <--> eNodeB1.pppMEHost;
        router5.pppg++ <--> Eth10G <--> eNodeB1.ppp;
        router5.pppg++ <--> Eth10G <--> router1.pppg++;
        router1.pppg++ <--> Eth10G <--> router2.pppg++;
        router3.pppg++ <--> Eth10G <--> router2.pppg++;
        pgw.pppg++ <--> Eth10G <--> router2.pppg++;
        router3.pppg++ <--> Eth10G <--> eNodeB3.pppMEHost;
        router7.pppg++ <--> Eth10G <--> eNodeB3.ppp;
        router7.pppg++ <--> Eth10G <--> router3.pppg++;
        eNodeB2.x2++ <--> Eth10G <--> eNodeB3.x2++;

        router8.pppg++ <--> Eth10G <--> meHost1.ppp++;
        router1.pppg++ <--> Eth10G <--> router8.pppg++;
        //meHost1.pppENB++ <--> Eth10G <--> eNodeB2.pppMEHost;
        //eNodeB1.ppp <--> Eth10G <--> pgw.pppg++;
        //eNodeB2.ppp <--> Eth10G <--> pgw.pppg++;


}
