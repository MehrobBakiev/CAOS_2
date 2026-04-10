MODULE_NAME = secret_module
obj-m += $(MODULE_NAME).o

KVER ?= $(shell uname -r)
KDIR := /lib/modules/$(KVER)/build
INSTALL_DIR := /lib/modules/$(KVER)/extra

all:
	make -C $(KDIR) M=$(CURDIR) modules

clean:
	make -C $(KDIR) M=$(CURDIR) clean

install: all
	install -d $(INSTALL_DIR)
	install -m 644 $(MODULE_NAME).ko $(INSTALL_DIR)/
	depmod -a $(KVER)
	echo "$(MODULE_NAME)" > /etc/modules-load.d/$(MODULE_NAME).conf
	modprobe $(MODULE_NAME)
	@echo "Module installed and loaded. It will auto-load on boot."

uninstall:
	-modprobe -r $(MODULE_NAME)
	rm -f $(INSTALL_DIR)/$(MODULE_NAME).ko
	rm -f /etc/modules-load.d/$(MODULE_NAME).conf
	depmod -a $(KVER)
	@echo "Module unloaded and uninstalled."

.PHONY: all clean install uninstall
