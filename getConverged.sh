#!/bin/bash

#echo "$(awk '$1>=100 && $7==0.0{print}' $1 | wc -l) $(awk '$1>=100{print}' $1 | wc -l)" | awk '{print $1/$2}'
awk 'BEGIN{summa=0;counta=0}$1>=100{summa+=$7;counta++}END{print summa/counta}' $1 
