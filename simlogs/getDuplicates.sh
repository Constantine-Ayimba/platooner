#!/bin/bash

k="0"
y="31"

declare TestArr=( )
declare vInf=( "meHost1.virtualisationInfrastructure" "meHost2.virtualisationInfrastructure" "meHost3.virtualisationInfrastructure" "meHost4.virtualisationInfrastructure" "meHost5.virtualisationInfrastructure" "meHost6.virtualisationInfrastructure" )
while [ $k -lt 19 ]
do
	maxVal=0
	totalus=0
	for i in "${vInf[@]}"
	do
		TestVal=( "$(awk '$5==1{print}' *Moved* | grep "$y $i $k " | wc -l)" )
		totalus=$[$totalus+$TestVal]
		if [ $TestVal -gt $maxVal ];
		then
			strCheck=$(echo "$y $i $k")
			maxVal=$TestVal
		fi		
	done
	partsPer=$( echo "$totalus $maxVal" | awk '{print $2/$1}' )
	TestArr+=( "$strCheck $partsPer" )
	k=$[$k+1]
	y=$[$y+20]
done

for i in "${TestArr[@]}"
do	
	echo -e "$i"	
done

