#!/bin/bash
beginAgain(){ 
	tail -1 MecMigrateLog | awk '{print $1}'
}
trap beginAgain 0
error() {
	exit 1
}
