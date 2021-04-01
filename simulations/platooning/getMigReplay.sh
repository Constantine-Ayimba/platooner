#!/bin/bash
awk -v needle=$2 -v meHost=$3 'BEGIN{minDist=1000}{if(sqrt(($1-needle)*($1-needle))<minDist && needle>=$1){meHost=$2;minDist=sqrt(($1-needle)*($1-needle))}}END{print meHost}' $1
