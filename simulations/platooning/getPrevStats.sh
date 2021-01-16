#!/bin/bash

MIGRATE_LOG="MecQueueLog"

if [ "$1" -gt "$2" ] ; then
	(( cutOffTime = $1-$2 ))
else
	(( cutOffTime = 0 ))
fi

cutOffTime2=$cutOffTime
if [ "$cutOffTime2" -gt "$2" ] ; then
	(( cutOffTime2 = $cutOffTime2-$2 ))
fi

#awk -v MecKandidat=$3 -v cO1=$cutOffTime -v cO2=$cutOffTime2 'BEGIN{summa=0;counta=0}$2==MecKandidat && $1<cO1 && $1>=cO2{summa+=($3+($3*$4));counta++}END{avg=0;if(counta>0){avg=summa/counta;}print avg}' $MIGRATE_LOG

miBias_ST=$(awk -v MecKandidat=$3 -v cO1=$cutOffTime -v cO2=$cutOffTime2 'BEGIN{sum=0;counta=0}$2==MecKandidat && $1<cO1 && $1>=cO2{sum+=$3;counta++}END{if(counta>0){print sum/counta}}' $MIGRATE_LOG)
miBias_Q=$(awk -v MecKandidat=$3 -v cO1=$cutOffTime -v cO2=$cutOffTime2 'BEGIN{sum=0;counta=0}$2==MecKandidat && $1<cO1 && $1>=cO2{sum+=$4;counta++}END{if(counta>0){print sum/counta}}' $MIGRATE_LOG)
	
echo "$miBias_ST $miBias_Q" | awk '{print ($1+($1*$2))}'