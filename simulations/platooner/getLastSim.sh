#!/bin/bash
if test -f MecMigrateLog; then
	tail -1 MecMigrateLog | awk '{print $1}'
fi
