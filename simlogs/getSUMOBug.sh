#!/bin/bash
declare pArr=( $(ls -ltra $1 | grep "$2" | grep platoon_run | awk -v parentDir=$1 '{print parentDir"/"$9}') )

CountErr=0
for i in "${pArr[@]}"
do
	lineCheck=$(grep "because there is no connection to the next edge" $i | wc -l)
	#lineCheck=$(awk '$1>390 {print}' $i | wc -l)
	if [ $lineCheck -gt 0 ];
	then
		(( CountErr=$CountErr+1 ))	
	fi
done
echo $CountErr
