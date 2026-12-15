KDIR ?= $(HOME)/embedded-kernel-project/linux

.PHONY: driver userspace clean static

driver:
	$(MAKE) -C $(KDIR) M=$(CURDIR)/driver modules

userspace:
	$(MAKE) -C userspace/driverctl

static:
	./scripts/static_analysis.sh

clean:
	$(MAKE) -C $(KDIR) M=$(CURDIR)/driver clean
	$(MAKE) -C userspace/driverctl clean
	rm -rf build
