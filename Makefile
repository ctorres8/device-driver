obj-m := mi_driver.o
mi_driver-objs := driver_main.o driver_fops.o tacometro.o isr.o display_lcd.o

KDIR ?= /lib/modules/$(shell uname -r)/build
PWD  := $(shell pwd)
MSG  ?= "Actualizacion de avances"

.PHONY: all clean push

all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean

push:
	git add .
	git commit -m "$(MSG)"
	git push