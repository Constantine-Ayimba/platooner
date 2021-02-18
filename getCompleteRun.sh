#!/bin/bash
declare pArr=( $(ls -ltra $1 | grep "$2" | grep MigEpsilons | awk -v parentDir=$1 '$5>1000{print parentDir"/"$9}') )

for i in "${pArr[@]}"
do
	lineCheck=$(awk '$1>380 && $8>0{print}' $i | wc -l)
	#lineCheck=$(awk '$1>380 {print}' $i | wc -l)
	if [ $lineCheck -gt 0 ];
	then
		echo -e "Check:\t$i"	
	fi
done
