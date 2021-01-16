#!/bin/bash

numCars=$3
awk -v sourceHost=$1 -v destinationHost=$2 '$2==sourceHost && $3==destinationHost{if(length($4)>0){print}}' HostSwitchLog | tail -$numCars | awk 'BEGIN{summa=0;counta=0}{summa+=$4;counta++}END{if(counta>0){print summa/counta}else{print "-1"}}'
