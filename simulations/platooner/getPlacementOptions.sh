#!/bin/bash

(( cutOffTime = $1-30 ))
declare pArr=( $(awk -v cOff=$cutOffTime '$1>=cOff{print $2}' MecMigrateLog | awk '!seen[$1]++') )
MecNow=$(cat quo_MecHost.conf)

Now_Bias=$(awk -v varAb=$cutOffTime -v varMec=$MecNow 'BEGIN{summa=0;counta=0}$1>=varAb && $2==varMec{summa+=$4;counta++}END{avg=0;if(counta>0){avg=summa/counta;}print avg}' MecMigrateLog)

for i in "${pArr[@]}"
do
	miBias=$(awk -v MecKandidat=$i -v cOff=$cutOffTime 'BEGIN{sum=0;counta=0}$2==MecKandidat && $1>=cOff{sum+=$4;counta++}END{if(counta>0){print sum/counta}}' MecMigrateLog)
	Delay_net=$(echo "$miBias $Now_Bias" | awk '{print ($1-$2)}')

	awk -v vBias=$Delay_net -v MecKandidat=$i -v varAb=$cutOffTime 'BEGIN{summa=0;counta=0}$1>=varAb{summa+=($1-$2+vBias);counta++}END{avg=0;if(counta>0){avg=summa/counta;}print MecKandidat,avg}' MecPlatoonLog

done
