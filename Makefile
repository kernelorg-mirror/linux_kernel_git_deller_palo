# Native PARISC/Linux Project Bootstrap Code
#
# Copyright (C) 2000 Hewlett Packard (Paul Bame, bame@puffin.external.hp.com)
# Copyright (C) 1999 Jason Eckhardt <jle@cygnus.com>
#                    Helge Deller <deller@gmx.de>
#                    Christopher Beard <cjbeard@thepuffingroup.com>
#                    Alex deVries <adevries@thepuffingroup.com>
#
# There is a good reason for using "-fwritable-strings", don't delete it.
#

ROOT = root=/dev/nfs
NFSROOT = nfsroot=15.1.49.59
CMDLINE = 0/vmlinux HOME=/ TERM=LINUX $(ROOT) $(NFSROOT)

all: topcheck makepalo makeipl

makepalo:
	cd palo && make KERNEL=${TOPDIR}

makeipl:
	cd ipl && make KERNEL=${TOPDIR}

lifimage:	all Makefile topcheck lifimage-only

lifimage-only:
	./palo/palo -s -b ipl/ipl -k ${TOPDIR}/vmlinux -c "$(CMDLINE)" lifimage

topcheck:
	@if [ -z "$(TOPDIR)" ] ; then \
	    echo 'You must set $$TOPDIR to the top of your parisc/linux kernel tree first'; \
	    false; \
	fi

clean:
	rm -f lifimage
	cd ipl && make clean
	cd palo && make clean

distclean:
	rm -f lifimage
	cd ipl && make distclean
	cd palo && make distclean
