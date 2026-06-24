#!/bin/bash
arm-linux-gnueabihf-gcc -march=armv7-a -mfpu=neon -mfloat-abi=hard adcAPP.c -o adcAPP
cp *APP ~/linux/nfs/rootfs/lib/modules/4.1.15/ -f