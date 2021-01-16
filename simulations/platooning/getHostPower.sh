#!/bin/bash

MIGRATE_LOG="MecQueueLog"
MEC_HOST_FILE="quo_MecHost.conf"

if [ "$1" -gt "$2" ] ; then
	(( cutOffTime = $1-$2 ))
else
	(( cutOffTime = 0 ))
fi
CandiCap=$(awk -v MecKandidat=$3 -v cOff=$cutOffTime 'BEGIN{summa=0;counta=0}$2==MecKandidat && $1>=cOff{summa+=$3;counta++}END{if(counta>0){print counta/summa}else{print "-1"}}' $MIGRATE_LOG)
CurrCap=$(awk -v MecKandidat=$4 -v cOff=$cutOffTime 'BEGIN{summa=0;counta=0}$2==MecKandidat && $1>=cOff{summa+=$3;counta++}END{if(counta>0){print counta/summa}else{print "-1"}}' $MIGRATE_LOG)

if [ "$3" = "$4" ] ; then
	echo "1 0"
else 
	if (( $(echo "$CandiCap > $CurrCap" |bc -l) )); then
		echo "$CurrCap $CandiCap" | awk '{print $1/$2, "1"}'
	else
		echo "$CurrCap $CandiCap" | awk '{print $2/$1, "-1"}'
	fi	
fi

