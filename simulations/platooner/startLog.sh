#!/bin/bash

#cp results/General-numUEs\=15-#0.vec "../../simlogs/$(date +'%s')_simResults"
mv MecQueueLog "../../simlogs/$(date +'%s')_MecQueueLog"
mv MecPlatoonLog "../../simlogs/$(date +'%s')_MecPlatoonLog"
mv MovedMecHosts "../../simlogs/$(date +'%s')_MovedMecHosts"
mv MigEpsilons "../../simlogs/$(date +'%s')_MigEpsilons"
mv HostSwitchLog "../../simlogs/$(date +'%s')_HostSwitchLog"

cp QMecMigrate_V7_Policy "../../simlogs/$(date +'%s')_QMecMigrate_V7_Policy"
