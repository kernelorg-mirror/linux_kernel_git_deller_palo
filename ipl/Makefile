CFILES=\
	byteio.c      elf64.c	    ipl.c	  offset.c      som.c \
	diskpart.c    ext2.c	    lib.c	  pdc_bootio.c  vsprintf.c \
	elf32.c	      fileio.c	    load.c	  pdc_cons.c

OFILES=$(CFILES:.c=.o)

INCLUDES=bootloader.h common.h load.h

###############{

# this might work with the cross compiler on x86 from the debian package
# XCOMPILE = hppa1.1-hp-linux-
# CC	= hppa1.1-hp-linux-gcc
# LD	= hppa1.1-hp-linux-ld 

# hpux cross compilation
CC	= hppa1.1-linux-gcc
LD	= hppa1.1-linux-ld

# Source sharing with palo
VPATH=../lib:.

CFLAGS	= -I${PA}/include -I../lib \
		-O2 -fwritable-strings -mdisable-fpregs -Wall
LDFLAGS  = -N -Ttext 0x500000 -e '$$START$$'

PA=/usr/src/linux

all:	ipl

ktest:
	@if [ ! -r ${PA}/include/asm/pdc.h ]; \
	then echo "ERROR: You must set PA to your linux kernel tree \
			for the parisc platform" >&2 ; \
	false ; \
	fi

# Must use milli.o from the kernel build env for now - probably not good
ipl:	load.h ktest crt0.o $(OFILES) build.o
	$(LD) $(LDFLAGS) -o ipl crt0.o $(OFILES) build.o $(PA)/arch/parisc/lib/milli.o
	-rm -f build.o

clean:
	rm -f ipl *.o

distclean: clean

build.o:
	echo "char *bld_info = \"`whoami`@`hostname` `date`\";" > build.c
	$(CC) $(CFLAGS) -c -o build.o build.c
	-rm -f build.c

.S.o:
	$(CC) -D__ASSEMBLY__ $(AFLAGS) -traditional -c -o $*.o $<

###############}

byteio.o \
ext2.o \
fileio.o \
lib.o \
offset.o \
pdc_bootio.o \
pdc_cons.o \
vsprintf.o :		bootloader.h

ipl.o :		bootloader.h load.h

diskpart.o :		common.h

elf32.o \
elf64.o \
load.o \
som.o :		common.h load.h

