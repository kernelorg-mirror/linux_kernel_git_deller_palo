CFILES=\
	byteio.c      elf64.c	    ipl.c	  offset.c      som.c \
	diskpart.c    ext2.c	    lib.c	  pdc_bootio.c  vsprintf.c \
	elf32.c	      fileio.c	    load.c	  pdc_cons.c	pdc_misc.c

OFILES=$(CFILES:.c=.o)

INCLUDES=bootloader.h common.h load.h

###############{

# cross compilation
CC	= hppa-linux-gcc
LD	= hppa-linux-ld

# Source sharing with palo
VPATH=../lib:.

CFLAGS	= -I. -I../lib -I../include -I../../include -O2 -fwritable-strings -mdisable-fpregs -Wall
LDFLAGS  = -N --Ttext 0x500000 -e '$$START$$'

all:	iplelf

iplelf:	load.h crt0.o $(OFILES) build.o
	$(LD) $(LDFLAGS) -o iplelf crt0.o $(OFILES) build.o `$(CC) -print-libgcc-file-name`
	-rm -f build.o

clean:
	rm -f iplelf *.o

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

