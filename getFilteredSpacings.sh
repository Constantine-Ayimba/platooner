#!/bin/bash

declare pArr=( $(ls -ltra "$1/"*platoon_run | grep "$4" | awk '{print $9}' | sort -g -k1,1n | awk -v parentDir=$1 -v upTo=$2 -v pickPoint=$3 'FNR>=1+(upTo*(pickPoint-1)) && FNR<=(upTo*pickPoint){print $1}') )

declare pLogger=( $(ls -ltra "$1/"*MecPlatoonLog | grep "$4" | awk '{print $9}' | sort -g -k1,1n | awk -v parentDir=$1 -v upTo=$2 -v pickPoint=$3 'FNR>=1+(upTo*(pickPoint-1)) && FNR<=(upTo*pickPoint){print $1}') )


echo "Files under consideration..."
ls -ltra "$1/"*platoon_run | grep "$4" | awk '{print $9}' | sort -g -k1,1n | awk -v parentDir=$1 -v upTo=$2 -v pickPoint=$3 'FNR>=1+(upTo*(pickPoint-1)) && FNR<=(upTo*pickPoint){print $1}'

kCounta=0
cat /dev/null > tmpRunAccess
for i in "${pArr[@]}"
do
	#platoonDir=$(echo "$i" | awk '{print substr($1,1,index($1,"/"))}')
	#platoonRun=$(echo "$i" | awk '{print substr($1,index($1,"/")+1)}')
	#platoonLog=$(echo "$platoonRun" | awk '{print substr($1,1,index($1,"_")-1)}' | awk '{print substr($1,1,10)}')
	#platoonLogger=$(ls -ltra "$platoonDir$platoonLog"*"MecPlatoon"* | awk '{print $9}')
	
	echo "Working through ${pLogger[$kCounta]} ..."

	TimePos=$(grep Teleport "$i" | awk 'FNR==1{print substr($0,index($0,"time"),index($0,"stage"))}' | awk '{print substr($1,6)}')
	if [ ${#TimePos} -gt 0 ]
	then
		awk -v filtPos=$TimePos '$2<filtPos{print}' "${pLogger[$kCounta]}" >> tmpRunAccess
	else
		cat "${pLogger[$kCounta]}" >> tmpRunAccess
	fi
	(( kCounta=kCounta+1 ))
done

sort -g -k2,2 tmpRunAccess > tmpRunAccess_1
awk '$2>30 && $7>-1 && $5>0{print}' tmpRunAccess_1 > tmpRunAccess

windowLength=10
startTime=30
stopTime=400

timeStretch=$startTime
cat /dev/null > tmpRunAccess_1
while [ $timeStretch -lt $stopTime ]
do
        awk -v ST=$timeStretch -v ET=$(( timeStretch+windowLength )) '$2>=ST && $2<=ET{print (ST+ET)/2,$0}' tmpRunAccess >> tmpRunAccess_1
        (( timeStretch=$timeStretch+$windowLength ))
done
mv tmpRunAccess_1 "$1/Stratified_$2_$3"
