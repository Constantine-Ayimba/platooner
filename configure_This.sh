#!/bin/bash
make -j $(nproc) clean
./configure --with-veins=../veins --with-inet=../inet --with-veins-inet=../veins/subprojects/veins_inet3
make -j $(nproc)
