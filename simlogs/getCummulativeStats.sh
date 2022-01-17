#!/bin/bash

declare pArr=( $(ls -ltra "$1/"*MecPlatoonLog | grep "$4" | awk '{print $9}' | sort -g -k1,1n | awk -v parentDir=$1 -v upTo=$2 -v pickPoint=$3 'FNR>=1+(upTo*(pickPoint-2)) && FNR<=(upTo*(pickPoint+1)){print $1}') )

echo "Files under consideration..."
ls -ltra "$1/"*MecPlatoonLog | grep "$4" | awk '{print $9}' | sort -g -k1,1n | awk -v parentDir=$1 -v upTo=$2 -v pickPoint=$3 'FNR>=1+(upTo*(pickPoint-3)) && FNR<=(upTo*(pickPoint+2)){print $1}'

cat /dev/null > tmpRunAccess
for i in "${pArr[@]}"
do
	cat "$i" >> tmpRunAccess
done

sort -g -k2,2 tmpRunAccess > tmpRunAccess_1
awk '$2>30 && $7>-1{print}' tmpRunAccess_1 > tmpRunAccess

windowLength=10
startTime=30
stopTime=400

timeStretch=$startTime

while [ $timeStretch -lt $stopTime ]
do
        N_o=$(awk -v ST=$timeStretch -v ET=$(( timeStretch+windowLength )) 'BEGIN{minVal=10}{if($2>=ST && $2<=ET && $7<minVal){minVal=$7}}END{print minVal}' tmpRunAccess)
        u_o=$(awk -v ST=$timeStretch -v ET=$(( timeStretch+windowLength )) 'BEGIN{summa=0;counta=0}{if($2>=ST && $2<=ET){summa+=$7;counta++}}END{if(counta>0){print summa/counta}else{print "0"}}' tmpRunAccess)
        s_o=$(awk -v ST=$timeStretch -v ET=$(( timeStretch+windowLength )) 'BEGIN{summa=0;counta=0}{if($2>=ST && $2<=ET){summa+=($7*$7);counta++}}END{if(counta>0){print summa/counta}else{print "-1"}}' tmpRunAccess)
        N_t=$(awk -v ST=$timeStretch -v ET=$(( timeStretch+windowLength )) 'BEGIN{maxVal=0}{if($2>=ST && $2<=ET && $7>maxVal){maxVal=$7}}END{print maxVal}' tmpRunAccess)

        #echo "$(( (2*timeStretch)+windowLength )) $N_o $N_t $u_o $s_o" | awk '{print ($1/2),$2,$3,($4*$4)/$5}'
        echo "$(( (2*timeStretch)+windowLength )) $N_o $N_t $u_o $s_o" | awk '{print ($1/2),($4*$4)/$5" \\\\"}'
        (( timeStretch=$timeStretch+$windowLength ))
done

