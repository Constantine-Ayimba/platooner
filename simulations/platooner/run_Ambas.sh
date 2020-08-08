#!/bin/bash
cd ~/src/platooner/simulations/platooner

for i in {1..30}
do
	./Q_MecMigrate.sh 2 > Q_Migrate_Log 2>&1 &  ./run -f omnetpp.ini -c General -r 0 -u Cmdenv > platoon_run_$(date +'%s') 2>&1 &
	sleep 600
done
