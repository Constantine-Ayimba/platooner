#!/bin/bash

(( cutOffTime = $1-30 ))

dLambda=$2
d_oga=$(awk -v cOff=$cutOffTime -v dL=$dLambda 'BEGIN{counta=0}$1>=cOff && $7>=0{if($7>(1.05*dL)){counta++}}END{print counta}' MecPlatoonLog) 
d_eps=$(awk -v cOff=$cutOffTime -v dL=$dLambda 'BEGIN{counta=0}$1>=cOff && $7>=0{if($7<(1.05*dL)){counta++}}END{print counta}' MecPlatoonLog) 
d_0=$(awk -v cOff=$cutOffTime -v dL=$dLambda 'BEGIN{counta=0}$1>=cOff && $7>=0{if($7<=(1.05*dL) && $7>=(1.05*dL)){counta++}}END{print counta}' MecPlatoonLog) 
d_all=$(awk -v cOff=$cutOffTime -v dL=$dLambda 'BEGIN{counta=0}$1>=cOff && $7>=0{counta++}END{print counta}' MecPlatoonLog)

echo "$d_eps $d_oga $d_0 $d_all" | awk '{print ($1/$4),($2/$4),($3/$4)}'
