#!/bin/bash
declare pArr=( $(ls -ltra $1 | grep "$2" | grep platoon_run | tail -15 | awk -v parentDir=$1 '{print parentDir"/"$9}') )

total_Sum=0
total=0
for i in "${pArr[@]}"
do
	declare simStats=( $(grep "simsec/sec=" $i | awk '{print substr($3,12)}' | awk 'BEGIN{summa=0;counta=0}{summa+=$1;counta++}END{if(counta>0){print summa,counta}}') )
	total_Sum=$(echo "$total_Sum ${simStats[0]}" | awk '{print $1+$2}')
	total=$(echo "$total ${simStats[1]}" | awk '{print $1+$2}')
done
echo "$total_Sum $total" | awk '$2>0{print $1/$2}'
