CFILES=\
	diskpart.c    elf64.c	    load.c	  paloio.c      som.c \
	elf32.c	      error.c	    palo.c

OFILES=$(CFILES:.c=.o)

INCLUDES=common.h load.h palo.h

###############{

CC=gcc
NATIVE=/usr/src/linux
CFLAGS=-O -I${NATIVE}/include -I../include -I../lib

# Source sharing with ipl
VPATH=../lib:.

all:	palo

ktest:
	@if [ ! -r ${NATIVE}/include/asm/byteorder.h ]; \
	then echo "ERROR: You must set NATIVE to your linux kernel tree \
			for this platform, not the target platform" >&2 ; \
	false ; \
	fi

palo:	load.h ktest $(OFILES) build.o
	$(CC) $(CFLAGS) $(LDFLAGS) -o palo $(OFILES) build.o
	-rm -f build.o

build.o:
	echo "char *bld_info = \"`whoami`@`hostname` `date`\";" > build.c
	$(CC) $(CFLAGS) -c -o build.o build.c
	-rm -f build.c

clean:
	rm -f palo *.o

distclean: clean


###############}

diskpart.o :		common.h

elf32.o \
elf64.o \
load.o :		common.h load.h

som.o :		common.h load.h

palo.o :		load.h palo.h

paloio.o :		palo.h

