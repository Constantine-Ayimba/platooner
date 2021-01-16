#!/bin/bash
oldHost=$(cat quo_MecHost.conf)
flock --exclusive --wait 1 quo_MecHost.conf cat quo_MecHost.tmp > quo_MecHost.conf
echo "$oldHost" > quo_MecHost.tmp
