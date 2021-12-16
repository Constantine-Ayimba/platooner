#!/bin/bash

if [ "$1" -gt "$2" ] ; then
	(( cutOffTime = $1-$2 ))
else
	(( cutOffTime = 0 ))
fi

awk -v cut1=$1 -v cut2=$cutOffTime -v HostNow=$3 '$2==HostNow && $1>cut2 && $1<=cut1{print ($5*$3)+$3}' MecQueueLog
