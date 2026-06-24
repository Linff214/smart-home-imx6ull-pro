#!/bin/bash
arm-linux-gnueabihf-gcc hc05APP.c -o hc05APP
cp *APP ~/linux/nfs/rootfs/lib/modules/4.1.15/ -f