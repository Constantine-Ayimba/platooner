#!/bin/bash

#cp results/General-numUEs\=15-#0.vec "../../simlogs/$(date +'%s')_simResults"
mv MecQueueLog "../../simlogs/$(date +'%s')_MecQueueLog"
mv MecPlatoonLog "../../simlogs/$(date +'%s')_MecPlatoonLog"
mv MovedMecHosts "../../simlogs/$(date +'%s')_MovedMecHosts"
mv MigEpsilons "../../simlogs/$(date +'%s')_MigEpsilons"
mv HostSwitchLog "../../simlogs/$(date +'%s')_HostSwitchLog"
#mv platoon_run "../../simlogs/$(date +'%s')_platoon_run"
cp QMecMigrate_V8_Policy "../../simlogs/$(date +'%s')_QMecMigrate_V8_Policy"
