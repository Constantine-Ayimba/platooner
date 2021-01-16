#!/bin/bash
MIGRATE_LOG="MecQueueLog"
if test -f $MIGRATE_LOG; then
	tail -1 $MIGRATE_LOG | awk '{print $1}'
fi
