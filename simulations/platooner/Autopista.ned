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

//mec
import lte.corenetwork.nodes.mec.MEHost;
import lte.corenetwork.nodes.mec.VirtualisationInfrastructure.VirtualisationInfrastructure;
import lte.corenetwork.nodes.mec.MEPlatform.MEPlatform;

network Autopista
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
            config = xmldoc("demo.xml");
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

        //# LTE modules
        channelControl: LteChannelControl {
            @display("p=461.00626,593.295;is=s");
        }
        binder: LteBinder {
            @display("p=740.2825,593.295;is=s");
        }
        server: StandardHost {
            @display("p=637.39124,84.18375;is=s;i=device/server");
        }
        router: Router {
            @display("p=637.39124,161.68625;i=device/smallrouter;is=s");
        }
        //router2: Router {
        //    @display("p=535.83624,163.0225;i=device/smallrouter;is=s");
        //}
        pgw: PgwStandardSimplified {
            nodeType = "PGW";
            @display("p=518.465,161.68625");
        }
        //edgeCompute: StandardHost {
        //    @display("p=618.6838,163.0225;i=device/server;is=vs");
        //}
        eNodeB1: eNodeB {
            @display("p=783.0425,216.4725;is=l");
        }
        eNodeB2: eNodeB {
            @display("p=196.42876,216.4725;is=l");
        }

        //eNodeB3: eNodeB {
        //    @display("p=845.84625,216.4725;is=l");
        //}
        //eNodeB4: eNodeB {
        //    @display("p=887.186,225.898;is=l");
        //}
        plexe: PlexeManager {
            @display("p=881.925,593.295");
        }
		 //# MEC module
        meHost1: MEHost {
            @display("p=783.0425,136.2975;is=s");
        }
        meHost2: MEHost {
            @display("p=196.42876,136.2975;is=s");
        }

    connections allowunconnected:

        server.pppg++ <--> Eth10G <--> router.pppg++;
        router.pppg++ <--> Eth10G <--> pgw.filterGate;

        pgw.pppg++ <--> Eth10G <--> eNodeB1.ppp;
        pgw.pppg++ <--> Eth10G <--> eNodeB2.ppp;
        //pgw.pppg++ <--> Eth10G <--> eNodeB3.ppp;
        //pgw.pppg++ <--> Eth10G <--> eNodeB4.ppp;

        //# X2 connections
        eNodeB1.x2++ <--> Eth10G <--> eNodeB2.x2++;

        meHost1.pppENB++ <--> Eth10G <--> eNodeB1.pppMEHost;
        meHost2.pppENB++ <--> Eth10G <--> eNodeB2.pppMEHost;
        //eNodeB2.x2++ <--> Eth10G <--> eNodeB3.x2++;
        //eNodeB3.x2++ <--> Eth10G <--> eNodeB1.x2++;

        //eNodeB3.x2++ <--> Eth10G <--> eNodeB4.x2++;
        //eNodeB2.x2++ <--> Eth10G <--> eNodeB4.x2++;
        //eNodeB4.x2++ <--> Eth10G <--> eNodeB1.x2++;

}

