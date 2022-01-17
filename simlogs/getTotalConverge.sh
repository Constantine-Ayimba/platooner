#!/bin/bash
FileSizeLim=$2
MigTimeLim=$3
declare pArr=( $(ls -ltra $1 | grep MigEpsilons | awk -v FSize=$FileSizeLim -v parentDir=$1 '$5>FSize{print parentDir"/"$9}') )

for i in "${pArr[@]}"
do
	lineCheck=$(tail -1 $i | awk -v MigLim=$MigTimeLim '$1>MigLim{print}' | wc -l)
	lineCheck_2=$(awk '$7!=0.01{print $7}' $i | wc -l)
	if [ $lineCheck -gt 0 -a  $lineCheck_2 -eq 0 ];
	then		
		echo -e "Check:\t$i"		
	fi
done
