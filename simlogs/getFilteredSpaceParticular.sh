#!/bin/bash

awk '$2>30 && $7>-1 && $5>0{print}' $1 > tmpRunAccess

windowLength=20
startTime=30
stopTime=400

timeStretch=$startTime
cat /dev/null > tmpRunAccess_1
while [ $timeStretch -lt $stopTime ]
do
        awk -v ST=$timeStretch -v ET=$(( timeStretch+windowLength )) '$2>=ST && $2<=ET{print (ST+ET)/2,$0}' tmpRunAccess >> tmpRunAccess_1
        (( timeStretch=$timeStretch+$windowLength ))
done
mv tmpRunAccess_1 "Stratified_$1"
