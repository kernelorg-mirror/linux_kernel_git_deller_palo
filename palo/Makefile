CFILES=\
	diskpart.c    elf64.c	    load.c	  paloio.c      som.c \
	elf32.c	      error.c	    palo.c

OFILES=$(CFILES:.c=.o)

INCLUDES=common.h load.h palo.h



###############{

CC=gcc
KERNEL=/usr/src/linux
CFLAGS=-O -I${KERNEL}/include -I../include

all:	palo

# We share lots of source files with ipl, but build them separately
# in case this is a cross-compile situation
load.h:
	ln -s ../lib/*.[ch] .
	@echo 'Please run make again' >&2
	@false

ktest:
	@if [ ! -r ${KERNEL}/include/asm/byteorder.h ]; \
	then echo "ERROR: You must set KERNEL to your linux kernel tree \
			for this platform, not the target platform" >&2 ; \
	false ; \
	fi

palo:	load.h ktest $(OFILES)
	$(CC) $(CFLAGS) $(LDFLAGS) -o palo $(OFILES)

clean:
	rm -f palo *.o

distclean: clean
	rm -f `ls ../lib`

bld_info.h:
	@echo \#define IPL_BLD_DATE \"`date`\" >> bld_info.h
	@echo \#define IPL_BLD_HOST \"`hostname`\" >> bld_info.h
	@echo \#define IPL_BLD_GUY \"`whoami`\" >> bld_info.h

###############}

diskpart.o :		common.h

elf32.o \
elf64.o \
load.o :		common.h load.h

som.o :		common.h load.h

palo.o :		load.h palo.h bld_info.h

paloio.o :		palo.h

