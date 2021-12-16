#!/bin/bash

while [ "1" -gt "0" ]
do
	cp ../policy/NormMigrator "../policy/$(date +'%s')_NormMigrator"	
	sleep 1200
done
