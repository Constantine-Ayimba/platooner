#!/bin/bash
xLimUp=$2
yUp=1.0
awk -v yUp=$yUp -v xLimUp=$xLimUp '{if(index($2,"\\\\")>0){if(substr($2,0,index($2,length($2)-2))<=yUp && $1<=xLimUp){print}}else{print}}' $1 > "Filtered_$1"
