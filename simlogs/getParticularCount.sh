#!/bin/bash
parentDir=$(awk 'FNR==1{print substr($2,1,index($2,"/"))}' $1)
#parentDir=$parentDir"/./"

#declare pArr=( $(ls -ltra $(awk '{print substr($2,1,index($2,"/")),substr($2,index($2,"/")+1,10)}' $1 | awk '{print $1$2"*Moved*"}') | awk -v pPath=$parentDir '{print pPath$9}' )

declare pArr=( $(ls -ltra "$parentDir"*"Moved"* | awk -v pPath=$parentDir '{print pPath$9}') )

for i in "${pArr[@]}"
do
	lineCheck=$(wc -l $i | awk '{print $1}')
	lineCheck2=$(awk '$6==1 && $7==0.01{print}' $i | wc -l)
	if [ $lineCheck -eq $2 -a $lineCheck2 -eq $lineCheck ];
	then		
		echo -e "look-up\t$i"		
	fi
done
