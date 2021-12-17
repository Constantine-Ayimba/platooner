#!/bin/bash

(( cutOffTime = $1-$3 ))
LOG_FILE="MecPlatoonLog"
dLambda=$2
#d_oga=$(awk -v cOff=$cutOffTime -v dL=$dLambda '$1>=cOff && $7>=0 && $7>(1.05*dL){print ($7-dL)/(0.05*dL)}' $LOG_FILE | awk 'BEGIN{summa=0;counta=0}{summa+=$1;counta++}END{if(counta>0){print summa/counta}else{print "0"}}'  | awk '{print ($1/(1+$1))}')

d_oga=$(awk -v cOff=$cutOffTime -v dL=$dLambda '$1>=cOff && $7>=0 && $7>(1.05*dL){print ($7-dL)/(0.05*dL)}' $LOG_FILE | awk 'BEGIN{summa=0;counta=0}{summa+=$1;counta++}END{if(counta>0){print summa/counta,counta}else{print "0","0"}}'  | awk '{print $2*($1/(1+$1))}')

#d_eps=$(awk -v cOff=$cutOffTime -v dL=$dLambda '$1>=cOff && $7>=0 && $7<(0.95*dL){print (dL-$7)/(0.05*dL)}' $LOG_FILE | awk 'BEGIN{summa=0;counta=0}{summa+=$1;counta++}END{if(counta>0){print summa/counta}else{print "0"}}'  | awk '{print ($1/(1+$1))}')

d_eps=$(awk -v cOff=$cutOffTime -v dL=$dLambda '$1>=cOff && $7>=0 && $7<(0.95*dL){print (dL-$7)/(0.05*dL)}' $LOG_FILE | awk 'BEGIN{summa=0;counta=0}{summa+=$1;counta++}END{if(counta>0){print summa/counta,counta}else{print "0","0"}}'  | awk '{print $2*($1/(1+$1))}')

#d_0=$(awk -v cOff=$cutOffTime -v dL=$dLambda '$1>=cOff && $7>=0 && $7<=(1.05*dL) && $7>=(0.95*dL){print sqrt(($7-dL)*($7-dL))/(0.05*dL)}' $LOG_FILE | awk 'BEGIN{summa=0;counta=0}{summa+=$1;counta++}END{if(counta>0){print summa/counta}else{print "0"}}'  | awk '{print ($1/(1+$1))}')

d_0=$(awk -v cOff=$cutOffTime -v dL=$dLambda '$1>=cOff && $7>=0 && $7<=(1.05*dL) && $7>=(0.95*dL){print sqrt(($7-dL)*($7-dL))/(0.05*dL)}' $LOG_FILE | awk 'BEGIN{summa=0;counta=0}{summa+=$1;counta++}END{if(counta>0){print summa/counta,counta}else{print "0","0"}}'  | awk '{print $2*(0.5-$1/(1+$1))}')

<<<<<<< HEAD

=======
>>>>>>> fb99ebe131280eafee22a40dddf5f09c27ce26b8
#d_collision=$(grep \<\!\>" Error" platoon_run | wc -l | awk '{if($1>0){print "1"}else{print "0"}}')

d_collision=$(awk -v cOff=$cutOffTime -v dL=$dLambda '$1>=cOff && $7>=0 && $7<(0.1*dL){print}' $LOG_FILE | wc -l | awk '{if($1>0){print "1"}else{print "0"}}')

R_com=$(awk -v cOff=$cutOffTime 'BEGIN{counta=0}$1>=cOff && $7>=0{if($8==0){counta++}}END{print counta}' $LOG_FILE) 
d_all=$(awk -v cOff=$cutOffTime 'BEGIN{counta=0}$1>=cOff && $7>=0{counta++}END{print counta}' $LOG_FILE)

echo "$d_eps $d_oga $d_0 $d_all $R_com $d_collision" | awk '{printf "%.2f %.2f %.2f %.2f %.0f %.0f\n",$1,$2,$3,($5/$4),$6,$4}'
