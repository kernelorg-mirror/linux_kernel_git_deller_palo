CFILES=\
	diskpart.c    elf64.c	    load.c	  paloio.c      som.c \
	elf32.c	      error.c	    palo.c

OFILES=$(CFILES:.c=.o)


INCLUDES=common.h load.h palo.h

###############{

CC=gcc
CFLAGS=-g -O -I../include -I../lib

OFILES2=mkbootable.o elf64.o load.o paloio.o som.o elf32.o

# Source sharing with ipl
VPATH=../lib:.

all:	palo mkbootable

palo:	$(OFILES) build.o
	$(CC) $(CFLAGS) $(LDFLAGS) -o palo $(OFILES) build.o
	-rm -f build.o

mkbootable:	$(OFILES2)
	$(CC) $(CFLAGS) $(LDFLAGS) -o mkbootable $(OFILES2)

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

