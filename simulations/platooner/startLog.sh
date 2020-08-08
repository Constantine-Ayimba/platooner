#!/bin/bash

mv MecMigrateLog "$(date +'%s')_MecMigrateLog"
mv MecPlatoonLog "$(date +'%s')_MecPlatoonLog"
mv MovedMecHosts "$(date +'%s')_MovedMecHosts"
cp QMecMigrate_V1_Policy "$(date +'%s')_QMecMigrate_V1_Policy"
