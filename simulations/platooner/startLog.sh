#!/bin/bash

mv MecQueueLog "../../simlogs/$(date +'%s')_MecQueueLog"
mv MecPlatoonLog "../../simlogs/$(date +'%s')_MecPlatoonLog"
mv MovedMecHosts "../../simlogs/$(date +'%s')_MovedMecHosts"
mv results/General-numUEs\=15-#0.vec "../../simlogs/$(date +'%s')_SimResults"
cp QMecMigrate_V3_Policy "../../simlogs/$(date +'%s')_QMecMigrate_V3_Policy"
