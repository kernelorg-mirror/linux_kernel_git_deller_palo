# Native PARISC/Linux Project Bootstrap Code
#
# Copyright (C) 2000 Hewlett Packard (Paul Bame, bame@puffin.external.hp.com)
# Copyright (C) 1999 Jason Eckhardt <jle@cygnus.com>
#                    Helge Deller <deller@gmx.de>
#                    Christopher Beard <cjbeard@thepuffingroup.com>
#                    Alex deVries <adevries@thepuffingroup.com>
#

# This is here temporarily for folks who still have the old linux makefile
ifeq ($(strip ${TOPDIR}),)
    PA=${TOPDIR}
endif

# here is one which should work for nearly everyone, unless they
# have a different name for their linux-2.3 tree:
ifeq ($(strip ${PA}),)
    PA=`pwd`/../linux-2.3
endif

#
# CROSS COMPILATION - see also README.CROSSCOMPILE
# May need to change cross-compiler name in ipl/Makefile too
#
# Try this for x86 and other non-PA x-compile
NATIVE=/usr/src/linux
# This works for x-compiling on hpux
# NATIVE=${PA}

# Choose at most one of RAMDISK or NFSROOT below
#
# Set RAMDISK to a ramdisk image to in order to load the ramdisk on the
# boot medium and make the default kernel command line to use it
#
RAMDISK = ${PA}/ramdisk.bin

#
# Set NFSROOT to the IP address of your NFS root server to make
# a kernel command line to use NFS root.  This is incompatible with
# RAMDISK above.  Though you can have both a ramdisk and an NFS root,
# as far as palo is concerned anyway, this Makefile doesn't help you
# do that and I'm not sure the kernel's very good at it right now either.
#
# NFSROOT = 15.1.49.59

ifneq ($(strip ${RAMDISK}),)
    PALOSTUFF=-r ${RAMDISK}
    ROOT=root=/dev/ram initrd=0/ramdisk
endif

ifneq ($(strip ${NFSROOT}),)
    PALOSTUFF=
    ROOT=root=/dev/nfs nfsroot=${NFSROOT}
endif

CMDLINE = 0/vmlinux HOME=/ TERM=LINUX $(ROOT)


all: ktest makepalo makeipl

ktest:
	@if [ ! -r ${PA}/include/asm/pdc.h ]; \
	then echo "ERROR: You must set PA to your linux kernel tree \
			for the parisc platform" >&2 ; \
	false ; \
	fi

makepalo:
	export PA=${PA}; export NATIVE=${NATIVE}; cd palo && make

makeipl:
	#export PA=${PA}; export NATIVE=${NATIVE}; env | sort
	#false
	export PA=${PA}; export NATIVE=${NATIVE}; cd ipl && make

lifimage:	all Makefile lifimage-only

lifimage-only:
	./palo/palo -s -b ipl/ipl -k ${PA}/vmlinux ${PALOSTUFF} \
		-c "${CMDLINE}" lifimage

clean:
	rm -f lifimage
	cd ipl && make clean
	cd palo && make clean

distclean:
	rm -f lifimage
	cd ipl && make distclean
	cd palo && make distclean
