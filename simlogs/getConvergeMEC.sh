#!/bin/bash
parentDir=$(awk 'FNR==1{print substr($2,1,index($2,"/"))}' $1)

#declare pArr=( $(ls -ltra $(awk '{print substr($2,1,index($2,"/")),substr($2,index($2,"/")+1,10)}' $1 | awk '{print $1$2"*Moved*"}') | awk -v pPath=$parentDir '{print pPath$9}' )

declare pArr=( $(awk '{print $2}' $1) )

for i in "${pArr[@]}"
do
	lineCheck=$(awk -v needle=$2 'index($2,needle)>0{print}' $i | wc -l)
	if [ $lineCheck -gt 0 ];
	then		
		echo -e "look-up\t$i"		
	fi
done
