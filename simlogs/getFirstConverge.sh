#!/bin/bash
declare pArr=( $(ls -ltra $1 | grep "$2" | grep MigEpsilons | awk -v parentDir=$1 '$5>1000{print parentDir"/"$9}') )

for i in "${pArr[@]}"
do
	lineCheck=$(tail -1 $i | awk '$1>490 && $8>-7.{print}' | wc -l)
	#lineCheck=$(awk '$1>780 {print}' $i | wc -l)
	if [ $lineCheck -gt 0 ];
	then
		#echo -e "Check:\t$i"	
		strCached=""
		cat /dev/null > tmpConvFile
		while IFS= read -r line
		do
 	 		strTmp=$(echo "$line" | awk '{print $2}')
			if [ "$strCached" != "$strTmp" ];
			then
				echo "$line" >> tmpConvFile
				strCached=$strTmp
			fi
		done < "$i"
		cuantaLinea=$(awk '$7>0.01{print}' tmpConvFile | wc -l)
		avgEpsilon=$(awk 'BEGIN{counta=0;summa=0}$7>0.01{summa+=$7;counta++}END{if(counta>0){print int(0.5+(summa/counta)*100)}else{print 1000}}' $i)
		#echo "Epsilon average: $avgEpsilon"
		if (( $cuantaLinea == 0 && $avgEpsilon < 10 ))
		then
			echo -e "Check:\t$i"
		fi
	fi
done
