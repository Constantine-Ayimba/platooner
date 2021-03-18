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

cutOffTime2=$cutOffTime
if [ "$cutOffTime2" -gt "$2" ] ; then
	(( cutOffTime2 = $cutOffTime2-$2 ))
else
	(( cutOffTime2 = 0 ))
fi

declare pArr=( $(awk -v cOff=$cutOffTime '$1>=cOff{print $2}' $MIGRATE_LOG | awk '!seen[$1]++') )
MecNow=$(cat $MEC_HOST_FILE)

#Now_Bias=$(awk -v varAb=$cutOffTime -v varMec=$MecNow 'BEGIN{summa=0;counta=0}$1>=varAb && $2==varMec{summa+=($3+($3*$4));counta++}END{avg=0;if(counta>0){avg=summa/counta;}print avg}' $MIGRATE_LOG)

Now_Bias_ST=$(awk -v varAb=$cutOffTime -v varMec=$MecNow 'BEGIN{summa=0;counta=0}$1>=varAb && $2==varMec{summa+=$3;counta++}END{avg=0;if(counta>0){avg=summa/counta;}print avg}' $MIGRATE_LOG)
Now_Bias_Q=$(awk -v varAb=$cutOffTime -v varMec=$MecNow 'BEGIN{summa=0;counta=0}$1>=varAb && $2==varMec{summa+=$4;counta++}END{avg=0;if(counta>0){avg=summa/counta;}print avg}' $MIGRATE_LOG)

NB=$( echo "$Now_Bias_ST $Now_Bias_Q" | awk '{print ($1+$1*$2)}')
NB_VAR=$(awk -v NBV=$NB -v varAb=$cutOffTime -v varMec=$MecNow 'BEGIN{summa=0;counta=0}$1>=varAb && $2==varMec{summa+=(($3+($3*$4))-NBV)^2;counta++}END{avg=0;if(counta>0){avg=summa/counta;}print avg}' $MIGRATE_LOG)

Now_Bias=$( echo "$Now_Bias_ST $Now_Bias_Q" | awk '{print ($1+($1*$2))}') 

for i in "${pArr[@]}"
do
	#miBias=$(awk -v MecKandidat=$i -v cOff=$cutOffTime 'BEGIN{sum=0;counta=0}$2==MecKandidat && $1>=cOff{sum+=($3+($3*$4));counta++}END{if(counta>0){print sum/counta}}' $MIGRATE_LOG)
	miBias_ST=$(awk -v MecKandidat=$i -v cOff=$cutOffTime 'BEGIN{sum=0;counta=0}$2==MecKandidat && $1>=cOff{sum+=$3;counta++}END{if(counta>0){print sum/counta}}' $MIGRATE_LOG)
	miBias_Q=$(awk -v MecKandidat=$i -v cOff=$cutOffTime 'BEGIN{sum=0;counta=0}$2==MecKandidat && $1>=cOff{sum+=$4;counta++}END{if(counta>0){print sum/counta}else{print 0}}' $MIGRATE_LOG)
	
	#MB=$( echo "$miBias_ST $miBias_Q" | awk '{print ($1+($1*$2))}')
	miBias=$( echo "$miBias_ST $miBias_Q" | awk '{print ($1+($1*$2))}')
	
	miBias_Q=$miBias_Q
	
	MB_VAR=$(awk -v MBV=$MB -v MecKandidat=$i -v cOff=$cutOffTime 'BEGIN{sum=0;counta=0}$2==MecKandidat && $1>=cOff{sum+=(($3+($3*$4))-MBV)^2;counta++}END{if(counta>0){print sum/counta}}' $MIGRATE_LOG)
	
	#miBias=$( echo "$miBias_ST $miBias_Q" | awk '{print ($1+($1*$2))}')
	#Delay_net=$(echo "$miBias $Now_Bias" | awk '{print ($1-$2)}')
	#awk -v thisBias=$miBias -v vBias=$Delay_net -v MecKandidat=$i -v varAb=$cutOffTime 'BEGIN{summa=0;counta=0}$1>=varAb{summa+=($1-$2+vBias);counta++}END{avg=0;if(counta>0){avg=summa/counta;}print MecKandidat,avg,thisBias}' $PLATOON_LOG
	
	miBias_ST=$(awk -v MecKandidat=$i -v cO1=$cutOffTime -v cO2=$cutOffTime2 'BEGIN{sum=0;counta=0}$2==MecKandidat && $1<cO1 && $1>=cO2{sum+=$3;counta++}END{if(counta>0){print sum/counta}}' $MIGRATE_LOG)
	miBias_Q_Prev=$(awk -v MecKandidat=$i -v cO1=$cutOffTime -v cO2=$cutOffTime2 'BEGIN{sum=0;counta=0}$2==MecKandidat && $1<cO1 && $1>=cO2{sum+=$4;counta++}END{if(counta>0){print sum/counta}else{print 0}}' $MIGRATE_LOG)
	
		
	MB_prev=$(echo "$miBias_ST $miBias_Q" | awk '{print ($1+($1*$2))}')

	#echo "$i $MB_VAR $MB $MB_prev $miBias " | awk '{miMEC=$3^(1/1);oMEC=0;if($2>0){oMEC=$3/($2^0.5)};print $1,miMEC,$5,$4^(1/1)}'
	echo "$i $miBias_Q $miBias $miBias_Q_Prev" # | awk '{miMEC=$3^(1/1);oMEC=0;if($2>0){oMEC=$3/($2^0.5)};print $1,miMEC,$5,$4^(1/1)}'
done
