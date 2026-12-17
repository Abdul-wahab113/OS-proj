obj-m += group_dev.o

KDIR ?= $(HOME)/kernel-work/linux-6.6.30

all:
	$(MAKE) -C $(KDIR) M=$(CURDIR) modules

clean:
	$(MAKE) -C $(KDIR) M=$(CURDIR) clean
