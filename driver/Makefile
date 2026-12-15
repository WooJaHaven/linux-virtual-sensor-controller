ifneq ($(KERNELRELEASE),)

obj-m += vsensor.o
vsensor-y := core/vsensor_core.o \
             core/vsensor_buffer.o \
             core/vsensor_ioctl.o \
             core/vsensor_sysfs.o \
             core/vsensor_debugfs.o \
             core/vsensor_telemetry.o

ccflags-y += -I$(src)/include -I$(src)/core

else

KDIR ?= $(HOME)/embedded-kernel-project/linux
PWD  := $(CURDIR)

.PHONY: all clean module

all module:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean

endif
