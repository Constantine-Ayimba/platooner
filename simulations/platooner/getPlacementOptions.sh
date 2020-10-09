#!/bin/bash

PLATOON_LOG="MecPlatoonLog"
#MIGRATE_LOG="MecMigrateLog"
MIGRATE_LOG="MecQueueLog"
MEC_HOST_FILE="quo_MecHost.conf"

if [ "$1" -gt "$2" ] ; then
	(( cutOffTime = $1-$2 ))
else
	(( cutOffTime = 0 ))
fi

declare pArr=( $(awk -v cOff=$cutOffTime '$1>=cOff{print $2}' $MIGRATE_LOG | awk '!seen[$1]++') )
MecNow=$(cat $MEC_HOST_FILE)

Now_Bias=$(awk -v varAb=$cutOffTime -v varMec=$MecNow 'BEGIN{summa=0;counta=0}$1>=varAb && $2==varMec{summa+=($3+($3*$4));counta++}END{avg=0;if(counta>0){avg=summa/counta;}print avg}' $MIGRATE_LOG)

for i in "${pArr[@]}"
do
	miBias=$(awk -v MecKandidat=$i -v cOff=$cutOffTime 'BEGIN{sum=0;counta=0}$2==MecKandidat && $1>=cOff{sum+=($3+($3*$4));counta++}END{if(counta>0){print sum/counta}}' $MIGRATE_LOG)
	Delay_net=$(echo "$miBias $Now_Bias" | awk '{print ($1-$2)}')

	awk -v thisBias=$miBias -v vBias=$Delay_net -v MecKandidat=$i -v varAb=$cutOffTime 'BEGIN{summa=0;counta=0}$1>=varAb{summa+=($1-$2+vBias);counta++}END{avg=0;if(counta>0){avg=summa/counta;}print MecKandidat,avg,thisBias}' $PLATOON_LOG

done
