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

# LD	= parisc-linux-ld
# AS	= parisc-linux-as
# CC	= parisc-linux-gcc
# STRIP	= parisc-linux-strip
# AS = parisc-linux-as
CC      = gcc

# RELOC is in HEX and defines to where the IPL-Bootloader will be
# relocated at run-time (You also have to change the value in main.S !)
RELOC = 0x500000

#MILLI =  ../../../lib/milli.o

BOOT_CFLAGS	= -O2 -fwritable-strings -mdisable-fpregs
BOOT_LDFLAGS  = -nostdlib -N -H -R$(RELOC) +vnocompatwarnings
# -H -nostdlib

# CFLAGS  =	$(BOOT_CFLAGS) $(INCLUDES) --pedantic -Wall
CFLAGS  =	$(BOOT_CFLAGS) $(INCLUDES)

INCLUDES = -I $(TOPDIR)/include

HEADERS =	ipl.h lif.h bld_info.h \
		copy-cache.h copy-of-som.h copy-pdc.h
CFILES  =	ipl.c rom_interface.c copy-cache.c util.c
SFILES  =	main.S

OCFILES =	$(CFILES:.c=.o)
OSFILES =	$(SFILES:.S=.o)
OFILES  =	$(OCFILES) $(OSFILES)


all: topcheck lifimage

lifimage:	mklifimage ipl isl_strip
	./mklifimage

topcheck:
	@if [ -z "$(TOPDIR)" ] ; then \
	    echo 'You must set $$TOPDIR to the top of your parisc/linux kernel tree first'; \
	    false; \
	fi

hpux_check:
ifneq ($(shell uname),HP-UX)
	@echo ""
	@echo "*******************************************************************"
	@echo "** The IPL bootloader currently only compiles and works on HP-UX **"
	@echo "** The Cross-Compiler also creates wrong code currently too !    **"
	@echo "*******************************************************************"
	@echo ""
endif

# The link order is VERY important since it is assumed the boot loader
# starts executing at address 0 relative to the start of its text segment!
ipl: hpux_check $(OFILES)
	$(LD) $(BOOT_LDFLAGS) main.o $(OCFILES) -o ipl

ipl.o: bld_info.h

bld_info.h:
	@echo \#define IPL_BLD_DATE \"`date`\" >> bld_info.h
	@echo \#define IPL_BLD_HOST \"`hostname`\" >> bld_info.h
	@echo \#define IPL_BLD_GUY \"`whoami`\" >> bld_info.h

clean:
ifeq ($(shell uname),HP-UX)
	rm -f *.o bld_info.h paloipl lifimage
	rm -f ipl	# do not remove ipl, if we cross-compile !
else
	@echo "*** IPL-Bootloader-files have not been removed for cross-compiling ***"
endif

dep: bld_info.h
	$(CPP) $(INCLUDES) -M *.c > .depend

