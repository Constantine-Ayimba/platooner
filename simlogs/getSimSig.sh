#!/bin/bash


pArr=( $(grep -R "$1" | grep "vec:vec" | awk '{print $2}') )

cat /dev/null > "$1_results"
for i in "${pArr[@]}"
do
	echo "working through ID $i"
	awk -v checker=$i '$1==checker{print}' General-numUEs\=10-#0.vec >> "$1_results"
done
