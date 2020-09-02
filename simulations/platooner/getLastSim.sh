#!/bin/bash
MIGRATE_LOG="MecMigrateLog"
if test -f MecMigrateLog; then
	tail -1 $MIGRATE_LOG | awk '{print $1}'
fi
