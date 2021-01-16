//
//                           SimuLTE
//
// This file is part of a software released under the license included in file
// "license.pdf". This license can be also found at http://www.ltesimulator.com/
// The above file and the present reference are part of the software itself,
// and cannot be removed from it.
//
package lte.simulations.platooning;


import inet.node.inet.NodeBase;
import lte.epc.PgwStandardSimplified;
import lte.epc.PgwStandard;
//
// Implements an EPC PDN Gateway (P-GW)
//
module PgwEdge extends PgwStandard
{
   
    gates:
		inout etherGate @labels(EtherFrame-conn);
}

//
// Implements a simplified version of the EPC PDN Gateway (P-GW)
//
module PgwEdgeSimplified extends PgwStandardSimplified
{    
    gates:    
		inout etherGate @labels(EtherFrame-conn);
}
