#!/bin/bash

while [ "1" -gt "0" ]
do
	cp ../policy/QMecMigrate_V15_Policy "../policy/$(date +'%s')_QMecMigrate_V15_Policy"	
	sleep 600
done
