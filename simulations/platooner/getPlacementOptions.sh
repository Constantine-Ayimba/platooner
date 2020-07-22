#!/bin/bash

(( cutOffTime = $1-30 ))
declare pArr=( $(awk -v cOff=$cutOffTime '$1>=cOff{print $2}' MecMigrateLog | awk '!seen[$1]++') )
for i in "${pArr[@]}"
do
	awk -v MecKandidat=$i -v cOff=$cutOffTime 'BEGIN{sum=0;counta=0}$2==MecKandidat && $1>=cOff{sum+=$4;counta++}END{if(counta>0){print MecKandidat,sum/counta}}' MecMigrateLog
done
