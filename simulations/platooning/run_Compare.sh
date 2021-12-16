#!/bin/bash
cd ~/src/platooner/simulations/platooning
for i in {1..2001}
do
	#Start in friendly territory
	echo meHost3.virtualisationInfrastructure > quo_MecHost.conf
	mv platoon_run "../../simlogs/$(date +'%s%3N')_platoon_run"
	#Remove previous simulation from memory
	#kill -9 $(ps -efa | grep opp_run | grep -v grep | awk '{print $2}')
	if [ $i -gt 1 ]
	then
		kill -9 $Current_PID
	fi

	echo "Now at Iteration $i ... "
	#mv ./results/General-numUEs*.vec "../../simlogs/$(date +'%s%3N')_SimResults"	
	mv MecQueueLog "../../simlogs/$(date +'%s%3N')_MecQueueLog"
	mv MecPlatoonLog "../../simlogs/$(date +'%s%3N')_MecPlatoonLog"
	mv MovedMecHosts "../../simlogs/$(date +'%s%3N')_MovedMecHosts"
	mv MigEpsilons "../../simlogs/$(date +'%s%3N')_MigEpsilons"
	mv HostSwitchLog "../../simlogs/$(date +'%s%3N')_HostSwitchLog"

	#sleep $(awk -v min=1 -v max=3 'BEGIN{srand(); print min+rand()*(max-min+1)}');
	./NormMigrator.sh 1 > NormMigrateLog 2>&1 &  ./run -f omnetpp_bolognaise.ini -c General -r 0 -u Cmdenv > platoon_run 2>&1 & Current_PID=$!
	echo "current background Process ID: $Current_PID"
	sleep 330
done
