KDIR ?= /lib/modules/$(shell uname -r)/build

.PHONY: driver userspace tests lifecycle clean static

driver:
	$(MAKE) -C "$(KDIR)" M="$(CURDIR)/driver" modules

userspace:
	./scripts/build_userspace.sh

tests: userspace
	./tests/scripts/run_userspace_tests.sh

lifecycle:
	./tests/scripts/run_lifecycle_test.sh

static:
	./scripts/static_analysis.sh

clean:
	$(MAKE) -C "$(KDIR)" M="$(CURDIR)/driver" clean
	$(MAKE) -C userspace/driverctl clean
	rm -rf build
