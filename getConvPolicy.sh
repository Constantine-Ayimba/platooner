#!/bin/bash

awk '{print substr($1,1,10)}' Convergence_totalus | awk '$1~/^[0-9]+$/{print}' | awk '$1>1611500452{print}' | sort -k 1n
