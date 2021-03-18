#!/bin/bash

windowLength=$(( $2*1 ))
startTime=$3
stopTime=$4

#echo "$startTime $stopTime $windowLength"
timeStretch=$startTime

while [ $timeStretch -lt $stopTime ]
do
        N_st=$(awk -v ST=$timeStretch -v ET=$(( timeStretch+windowLength )) 'BEGIN{sumTimes=0}{if($1>=ST && $1<=ET){sumTimes+=$3}}END{print sumTimes}' $1)
	N_q=$(awk -v ST=$timeStretch -v ET=$(( timeStretch+windowLength )) 'BEGIN{sumTimes=0}{if($1>=ST && $1<=ET){sumTimes+=$4}}END{print sumTimes}' $1)
		
        N_t=$(awk -v ST=$timeStretch -v ET=$(( timeStretch+windowLength )) '{if($1>=ST && $1<=ET){print}}' $1 | wc -l)

        #echo "$(( (2*timeStretch)+windowLength )) $N_st $N_q $N_t" | awk '{if($4>0){print ($1/2),(($3/$4)*($2/$4))}}'
        echo "$(( (2*timeStretch)+windowLength )) $N_q $N_t" | awk '{if($3>0){print ($1/2),($2/$3)}else{print ($1/2),0}}'
        (( timeStretch=$timeStretch+$windowLength ))
done
