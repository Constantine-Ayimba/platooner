#!/bin/bash

cat /dev/null > combined_RTT
for i in {1..29}
do
	awk -v carID=$i '{print $3,$2,carID}' "car_"$i"_RTT" >> combined_RTT
done
