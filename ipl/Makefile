CFILES=\
	byteio.c      elf64.c	    ipl.c	  offset.c      som.c \
	diskpart.c    ext2.c	    lib.c	  pdc_bootio.c  vsprintf.c \
	elf32.c	      fileio.c	    load.c	  pdc_cons.c

OFILES=$(CFILES:.c=.o)

INCLUDES=bld_info.h bootloader.h common.h load.h

###############{

# this might work with the cross compiler on x86 from the debian package
# XCOMPILE = hppa1.1-hp-linux-
# CC	= hppa1.1-hp-linux-gcc
# LD	= hppa1.1-hp-linux-ld 

# hpux cross compilation
CC	= hppa1.1-linux-gcc
LD	= hppa1.1-linux-ld

CFLAGS	= -I${KERNEL}/include -O2 -fwritable-strings -mdisable-fpregs -Wall
LDFLAGS  = -N -Ttext 0x500000 -e '$$START$$'

KERNEL=/usr/src/linux

all:	ipl

# We share lots of source files with palo, but build them separately
# in case this is a cross-compile situation
load.h:
	ln -s ../lib/*.[ch] .
	@echo 'Please run make again' >&2
	@false

ktest:
	@if [ ! -r ${KERNEL}/include/asm/pdc.h ]; \
	then echo "ERROR: You must set KERNEL to your linux kernel tree \
			for the parisc platform" >&2 ; \
	false ; \
	fi

# Must use milli.o from the kernel build env for now - probably not good
ipl:	load.h ktest crt0.o $(OFILES)
	$(LD) $(LDFLAGS) -o ipl crt0.o $(OFILES) $(KERNEL)/arch/parisc/lib/milli.o

clean:
	rm -f ipl *.o

distclean: clean
	rm -f `ls ../lib`

bld_info.h:
	@echo \#define IPL_BLD_DATE \"`date`\" >> bld_info.h
	@echo \#define IPL_BLD_HOST \"`hostname`\" >> bld_info.h
	@echo \#define IPL_BLD_GUY \"`whoami`\" >> bld_info.h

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

ipl.o :		bootloader.h load.h bld_info.h

diskpart.o :		common.h

elf32.o \
elf64.o \
load.o \
som.o :		common.h load.h

