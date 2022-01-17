#!/bin/bash
declare pArr=( $(ls -ltra $1"/"*platoon_run | grep "$2" | awk '{print $9}') )

for i in "${pArr[@]}"
do
	lineCheck=$(grep "Simulation time limit reached" $i | wc -l)
	#lineCheck=$(tail -1 $i | awk '$1>390 && $8>-7.0{print}' | wc -l)
	#lineCheck=$(awk '$1>390 {print}' $i | wc -l)
	if [ $lineCheck -gt 0 ];
	then
		#ls -ltra $(echo $i | awk '{print substr($1,3,9)"*Moved*"}') | awk -v parentDir=$1 '{print parentDir"/"$9}'
		echo -e "check\t$i"
	fi
done
