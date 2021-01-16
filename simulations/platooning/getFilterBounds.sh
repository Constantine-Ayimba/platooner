#!/bin/bash

MIGRATE_LOG="MecQueueLog"

cutOffTime=$2
cutOffTime2=$3


awk -v MecKandidat=$1 -v cO1=$cutOffTime -v cO2=$cutOffTime2 '$2==MecKandidat && $1<cO1 && $1>=cO2{print $3+($3*$4)}' $MIGRATE_LOG
