#!/bin/bash
arm-linux-gnueabihf-gcc -march=armv7-a -mfpu=neon -mfloat-abi=hard lightAPP.c -o lightAPP
cp lightAPP ~/linux/nfs/rootfs/lib/modules/4.1.15/ -f
