#!/bin/bash
cd ~/src/platooner/simulations/platooner

for i in {1..15}
do
	echo "Now at Iteration $i ... "
	cp ./results/General-numUEs=15-#0.vec "../../simlogs/$(date +'%s')_SimResults"
	#./QMecMigrate_V2.sh 2 > QMigrateLog 2>&1 &  ./run -f omnetpp.ini -c General -r 0 -u Cmdenv > platoon_run_$(date +'%s') 2>&1 &
	#./QMecMigrate_V3.sh 2 > QMigrateLog 2>&1 &  ./run -f omnetpp_3nodes.ini -c General -r 0 -u Cmdenv > ../../simlogs/platoon_run_$(date +'%s') 2>&1 &
	./QMecMigrate_V6.sh 2 > QMigrateLog 2>&1 &  ./run -f omnetpp_2nodes.ini -c General -r 0 -u Cmdenv > ../../simlogs/platoon_run_$(date +'%s') 2>&1 &
	sleep 3000
done
