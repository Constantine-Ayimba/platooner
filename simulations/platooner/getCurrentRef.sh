#!/bin/bash
(( lookDesde=$1-30 ))
MecNow=$2
awk -v varAb=$lookDesde -v varMec=$MecNow 'BEGIN{summa=0;counta=0}$1>=varAb && $2==varMec{summa+=$4;counta++}END{avg=0;if(counta>0){avg=summa/counta;}print avg}' MecMigrateLog
