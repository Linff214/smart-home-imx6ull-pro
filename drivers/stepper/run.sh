#!/bin/bash
make
arm-linux-gnueabihf-gcc -march=armv7-a -mfpu=neon -mfloat-abi=hard stepperAPP.c -o stepperAPP
cp stepper.ko stepperAPP ~/linux/nfs/rootfs/lib/modules/4.1.15/ -f
