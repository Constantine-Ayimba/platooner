#!/bin/bash
cd ~/src/platooner/simulations/platooner

for i in {1..20}
do
	#./QMecMigrate_V2.sh 2 > QMigrateLog 2>&1 &  ./run -f omnetpp.ini -c General -r 0 -u Cmdenv > platoon_run_$(date +'%s') 2>&1 &
	#./QMecMigrate_V3.sh 2 > QMigrateLog 2>&1 &  ./run -f omnetpp_3nodes.ini -c General -r 0 -u Cmdenv > ../../simlogs/platoon_run_$(date +'%s') 2>&1 &
	./QMecMigrate_V3.sh 2 > QMigrateLog 2>&1 &  ./run -f omnetpp_2nodes.ini -c General -r 0 -u Cmdenv > ../../simlogs/platoon_run_$(date +'%s') 2>&1 &
	sleep 900
done
