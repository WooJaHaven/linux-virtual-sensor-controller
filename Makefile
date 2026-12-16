KDIR ?= /lib/modules/$(shell uname -r)/build

.PHONY: driver userspace tests clean static

driver:
	$(MAKE) -C "$(KDIR)" M="$(CURDIR)/driver" modules

userspace:
	./scripts/build_userspace.sh

tests: userspace
	./tests/scripts/run_userspace_tests.sh

static:
	./scripts/static_analysis.sh

clean:
	$(MAKE) -C "$(KDIR)" M="$(CURDIR)/driver" clean
	$(MAKE) -C userspace/driverctl clean
	rm -rf buildKDIR ?= $(HOME)/embedded-kernel-project/linux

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
