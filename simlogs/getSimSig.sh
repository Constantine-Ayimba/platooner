#!/bin/bash


pArr=( $(grep "$2" $1 | grep "vector" | awk '{print $2}') )

cat /dev/null > "$1_$2_results"
for i in "${pArr[@]}"
do
	echo "working through ID $i"
	awk -v checker=$i '$1==checker{print}' $1 >> "$1_$2_results"
done
