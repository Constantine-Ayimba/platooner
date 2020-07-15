#!/bin/bash
#args (1)UE_ID (2)simTime (3)x-pos (4)y-pos (5)z-pos
FILE=MigrateLog_UE
if [[ -f "$FILE" ]]; then
	awk -v var_UE=$1 -v var_Time=$2 -v var_x=$3 -v var_y=$4 -v var_z=$5  '{if((var_UE==$2) && (sqrt(($1-var_Time)*($1-var_Time))<0.01)){print var_Time,$2,$3,$7,sqrt(($4-var_x)*($4-var_x) + ($5-var_y)*($5-var_y) + ($6-var_z)*($6-var_z))}}' $FILE | tac | awk '!seen[$2,$3]++' | tac >> MecMigrateLog
fi
