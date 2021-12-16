#!/bin/bash

if [ "$1" -gt "$2" ] ; then
	(( cutOffTime = $1-$2 ))
else
	(( cutOffTime = 0 ))
fi

awk -v cut1=$1 -v cut2=$cutOffTime -v HostNow=$3 '$2>cut2 && $2<=cut1 && $4==HostNow{print $1-$2}' MecPlatoonLog
