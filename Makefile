# Native PARISC/Linux Project Bootstrap Code
#
# Copyright (C) 1999 Jason Eckhardt <jle@cygnus.com>
#                    Helge Deller <deller@gmx.de>
#                    Christopher Beard <cjbeard@thepuffingroup.com>
#                    Alex deVries <adevries@thepuffingroup.com>
#
# Builds IPL. Currently, the makefile only builds the IPL code, and
# generates a LIF volume.
#
# Building IPL requires HP-UX 11's linker, so we're going to just
# fudge this for building the Linux kernel by enclosing essentially
# the ipl binary in the tree.
#
# There is a good reason for using "-fwritable-strings", don't delete it.
#


CC      = gcc  -I${L}/include

# RELOC is in HEX and defines to where the IPL-Bootloader will be
# relocated at run-time (You also have to change the value in main.S !)
# ??????????
RELOC = 0x500000

BOOT_CFLAGS	= -O2 -fwritable-strings -mdisable-fpregs -Wall
BOOT_LDFLAGS  = -nostdlib -N -H -R$(RELOC) +vnocompatwarnings -e '$$START$$'

CFLAGS  =	$(BOOT_CFLAGS) $(INCLUDES) -Wall
# CFLAGS  =	$(BOOT_CFLAGS) $(INCLUDES)

INCLUDES = 

HEADERS =	copy-pdc.h
CFILES  =	ipl.c vsprintf.c lib.c byteio.c pdc_bootio.c fileio.c \
			offset.c ext2.c pdc_cons.c diskpart.c load.c \
			som.c elf32.c elf64.c
SFILES  =	crt0.S

OCFILES =	$(CFILES:.c=.o)
OSFILES =	$(SFILES:.S=.o)
OFILES  =	$(OCFILES) $(OSFILES)

PCFILES = palo.c error.c diskpart.c unwind.c load.c som.c elf32.c elf64.c \
		paloio.c
POFILES = $(PCFILES:.c=.o)

all: palo

lifimage:	palo ipl Makefile topcheck
	palo -s -b ipl -k ${TOPDIR}/vmlinux \
		-c "0/vmlinux HOME=/ TERM=LINUX console=tty" lifimage

topcheck:
	@if [ -z "$(TOPDIR)" ] ; then \
	    echo 'You must set $$TOPDIR to the top of your parisc/linux kernel tree first'; \
	    false; \
	fi

fake.disk: palo ipl Makefile ${L}/vmlinux
	palo -c "foo bar bazzzzz" \
		-b ipl \
		-I fake.disk

foo: palo ipl Makefile ${L}/vmlinux
	palo -c "foo bar bazzzzz" \
		-k ${L}/vmlinux \
		-b ipl \
		-r ${L}/ramdisk.bin \
		-s foo

palo: $(POFILES)
	$(CC) -Wl,-N $(CFLAGS) $(LDFLAGS) -o palo $(POFILES)

ipl: $(OFILES) Makefile
	$(LD) $(BOOT_LDFLAGS) $(OSFILES) $(OCFILES) -o ipl

ipl.o:	copy-pdc.h bld_info.h

bld_info.h:
	@echo \#define IPL_BLD_DATE \"`date`\" >> bld_info.h
	@echo \#define IPL_BLD_HOST \"`hostname`\" >> bld_info.h
	@echo \#define IPL_BLD_GUY \"`whoami`\" >> bld_info.h

clean:
	rm -f *.o ipl palo

dep: bld_info.h
	$(CPP) $(INCLUDES) -M *.c > .depend

include .depend
