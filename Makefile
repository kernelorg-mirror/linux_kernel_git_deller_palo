# Native PARISC/Linux Project Bootstrap Code
#
# Copyright (C) 2000 Hewlett Packard (Paul Bame, bame@puffin.external.hp.com)
# Copyright (C) 1999 Jason Eckhardt <jle@cygnus.com>
#                    Helge Deller <deller@gmx.de>
#                    Christopher Beard <cjbeard@thepuffingroup.com>
#                    Alex deVries <adevries@thepuffingroup.com>
#

# This is here temporarily for folks who still have the old linux makefile
ifneq ($(strip ${TOPDIR}),)
    PA=${TOPDIR}
endif

# here is one which should work for nearly everyone, unless they
# have a different name for their linux-2.3 tree:
ifeq ($(strip ${PA}),)
    PA := $(shell pwd)/../linux-2.3
endif

export PA

# Choose at most one of RAMDISK or NFSROOT below
#
# Set RAMDISK to a ramdisk image to in order to load the ramdisk on the
# boot medium and make the default kernel command line to use it
#
# RAMDISK = ${PA}/ramdisk.bin

#
# Set NFSROOT to the IP address of your NFS root server to make
# a kernel command line to use NFS root.  This is incompatible with
# RAMDISK above.  Though you can have both a ramdisk and an NFS root,
# as far as palo is concerned anyway, this Makefile doesn't help you
# do that and I'm not sure the kernel's very good at it right now either.
#
NFSROOT = 10.10.10.2

ifneq ($(strip ${RAMDISK}),)
    PALOSTUFF=-r ${RAMDISK}
    ROOT=root=/dev/ram initrd=0/ramdisk
endif

ifneq ($(strip ${NFSROOT}),)
    PALOSTUFF=
    ROOT=root=/dev/nfs nfsroot=${NFSROOT}
endif

#
# Autoselect CONSOLE="console=tty0" if STI-console is activated.
#
ifeq ($(strip ${CONFIG_STI_CONSOLE}),y)
CONSOLE = console=tty0
else
CONSOLE =
endif

CMDLINE = 0/vmlinux HOME=/ TERM=LINUX $(ROOT) $(CONSOLE)


all: makepalo makeipl

makepalo:
	cd palo && make

makeipl:
	cd ipl && make

lifimage:	all Makefile lifimage-only

lifimage-only: ${PA}/vmlinux iplboot
	./palo/palo -s -b iplboot -k ${PA}/vmlinux ${PALOSTUFF} \
		-c "${CMDLINE}" lifimage

iplboot:	makepalo makeipl
	./palo/mkbootable ipl/iplelf iplboot

clean:
	rm -f lifimage
	cd ipl && make clean
	cd palo && make clean

distclean:
	rm -f lifimage
	cd ipl && make distclean
	cd palo && make distclean
