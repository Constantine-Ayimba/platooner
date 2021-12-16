#!/bin/bash

awk -v MecHost=$1 -v ST=$2 -v ET=$3 '$2==MecHost && $1>=ST && $1<ET{print $1,$4}' MecQueueLog 
