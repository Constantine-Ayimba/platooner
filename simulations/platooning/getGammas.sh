#!/bin/bash

(( cutOffTime = $1-$3 ))

dLambda=$2
GammaPos=$(awk -v cOff=$cutOffTime -v dL=$dLambda '$1>=cOff && $7>=0 && $7>dL {print int(($7-dL)/(0.05*dL))}' MecPlatoonLog | awk 'BEGIN{summa=0;counta=0}{summa+=$1;counta++}END{if(counta>0){print summa/counta}else{print "0"}}')

GammaNeg=$(awk -v cOff=$cutOffTime -v dL=$dLambda '$1>=cOff && $7>=0 && $7<dL {print int((dL-$7)/(0.05*dL))}' MecPlatoonLog | awk 'BEGIN{summa=0;counta=0}{summa+=$1;counta++}END{if(counta>0){print summa/counta}else{print "0"}}')

echo "$GammaNeg $GammaPos" | awk '{print ($1/(1+$1)),($2/(1+$2))}'
