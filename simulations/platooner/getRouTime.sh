#!/bin/bash

ROUTING_LOG="CoreRoutingLog"

if [ "$1" -gt "$2" ] ; then
	(( cutOffTime = $1-$2 ))
else
	(( cutOffTime = 0 ))
fi

numCars=$4
sourceHops=$(awk -v destinationHost=$3 -v cOff=$cutOffTime '$2==destinationHost  && $1>=cOff {if(length($3)>0){print}}' $ROUTING_LOG | tail -$numCars | awk 'BEGIN{summa=0;counta=0}{summa+=$3;counta++}END{if(counta>0){print summa/counta}else{print "0"}}')

CoreHops=$(awk -v cOff=$cutOffTime 'index($2,"eNodeB")==0  && $1>=cOff {if(length($3)>0){print}}' $ROUTING_LOG | tail -$numCars | awk 'BEGIN{summa=0;counta=0}{summa+=$3;counta++}END{if(counta>0){print summa/counta}else{print "0.001"}}')

echo "$sourceHops $CoreHops"