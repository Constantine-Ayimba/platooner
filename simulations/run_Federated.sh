#!/bin/bash

rm -r platooning_*;
#for i in {1..2}
i="1"

while [ $i -le "$1" ]
do
	cp -r platooning "platooning_$i";
	
	cd "platooning_$i";
	
	find . -name 'run_Ambas.sh' -exec sed -i -e 's/simulations\/platooning/'"\simulations\/platooning_$i"'/g' {} \;

	find . -name '*.ned' -exec sed -i -e 's/platooning/'"platooning_$i"'/g' {} \;
	
	find . -name '*.ini' -exec sed -i -e 's/platooning/'"platooning_$i"'/g' {} \;
	
	#find . -name '*.ned' -exec sed -i -e 's/lte\.'"platooning_$i"'\.PlexeManager/lte\.platooning\.PlexeManager/g' {} \;
	#find . -name '*.ned' -exec sed -i -e 's/lte\.'"platooning_$i"'\.utilities/lte\.platooning\.PlexeManager/g' {} \;
	i=$[$i+1]
	nohup ./run_Ambas.sh &

	cd ..;
	#sleep $(awk -v varSeeder=$(date +'%s%9N') -v min=1 -v max=3 'BEGIN{srand(int(substr(varSeeder,11))); print min+rand()*(max-min+1)}')
	sleep 5
done

while [ "1" -gt "0" ]
do
	cp ../policy/QMecMigrate_V15_Policy "../policy/$(date +'%s')_QMecMigrate_V15_Policy"	
	sleep 600
done
