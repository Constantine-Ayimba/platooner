#!/bin/bash

flock --exclusive --wait 2 quo_MecHost.conf cat quo_MecHost.tmp > quo_MecHost.conf
