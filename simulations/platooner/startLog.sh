#!/bin/bash

#cp results/General-numUEs\=15-#0.vec "../../simlogs/$(date +'%s')_simResults"
mv MecQueueLog "../../simlogs/$(date +'%s')_MecQueueLog"
mv MecPlatoonLog "../../simlogs/$(date +'%s')_MecPlatoonLog"
mv MovedMecHosts "../../simlogs/$(date +'%s')_MovedMecHosts"
mv HostSwitchLog "../../simlogs/$(date +'%s')_HostSwitchLog"
cp QMecMigrate_V6_Policy "../../simlogs/$(date +'%s')_QMecMigrate_V6_Policy"
