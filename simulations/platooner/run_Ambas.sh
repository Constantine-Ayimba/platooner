#!/bin/bash
cd ~/src/platooner/simulations/platooner

for i in {1..120}
do
	#Start in friendly territory
	echo meHost3.virtualisationInfrastructure > quo_MecHost.conf
	#Remove previous simulation from memory
	kill -9 $(ps -efa | grep opp_run | grep -v grep | awk '{print $2}')
	echo "Now at Iteration $i ... "
	cp ./results/General-numUEs=15-#0.vec "../../simlogs/$(date +'%s')_SimResults"	
	./QMecMigrate_V7.sh 2 > QMigrateLog 2>&1 &  ./run -f omnetpp_bologna.ini -c General -r 0 -u Cmdenv > ../../simlogs/platoon_run_$(date +'%s') 2>&1 &
	sleep 400
done
