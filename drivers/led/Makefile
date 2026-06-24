KERNELDIR := /home/book/100ask_imx6ull-sdk/Linux-4.9.88

CURRENT_PATH := $(shell pwd)
obj-m := leddriver.o

build:kernel_modules

kernel_modules:
	$(MAKE) -C $(KERNELDIR) M=$(CURRENT_PATH) modules
	
clean:
	$(MAKE) -C $(KERNELDIR) M=$(CURRENT_PATH) clean