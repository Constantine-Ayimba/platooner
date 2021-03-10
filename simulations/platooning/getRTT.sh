#!/bin/bash

for i in {0..29}
do
	awk -v carPos=$i '$2==carPos && $1>0{print $1,$3}' PacketLogs | sort -g -k 2n | awk '!seen[$2]++' > sentPackets.log
	awk -v carPos=$i '$2==carPos && $1>0{print $1,$3}' PacketLogs | sort -g -k 2n | tac | awk '!seen[$2]++' | tac > rcvdPackets.log
	awk 'NR==FNR{A[$2]=$0;next}{print A[$2],$1}' sentPackets.log rcvdPackets.log | awk '{timeDiff=$3-$1;if(timeDiff<0){timeDiff=0-timeDiff};print $2,timeDiff,$1}' > "car_"$i"_RTT"
done
