/* 
 * This file is subject to the terms and conditions of the GNU General Public
 * License.  See the file "COPYING" in the main directory of this archive
 * for more details.
 *
 * Copyright (C) Hewlett-Packard (Paul Bame) paul_bame@hp.com
 */
#include <unistd.h>
#include <stdio.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/stat.h>
#include "palo.h"

int
seekwrite(int fd, char *buf, unsigned size, unsigned where)
{
    char check[1024];
    int n = size < sizeof check ? size : sizeof check;
    off_t off;

    if (0) printf("seekwrite(%d, %p, %u, %u)\n", fd, buf, size, where);

    fsync(fd);
    if (lseek(fd, where, SEEK_SET) != where)
    {
	perror("lseek");
	exit(10);
    }

    if (write(fd, buf, size) == -1)
    {
	perror("write");
	exit(10);
    }

    if ((off = lseek(fd, 0, SEEK_CUR)) != where + size)
    {
	fprintf(stderr, "position %ld not %u\n", off, where + size);
	exit(10);
    }

    fsync(fd);

    /* readback */
    if (lseek(fd, where, SEEK_SET) != where)
    {
	perror("lseek2");
	exit(10);
    }

    if (read(fd, check, n) != n)
    {
	perror("readback(check)");
	exit(10);
    }

    if (memcmp(check, buf, n) != 0)
    {
	fprintf(stderr, "readback failed!\n");
	exit(10);
    }

    /* leave the file positioned where expected */
    if (lseek(fd, where + size, SEEK_SET) != where + size)
    {
	perror("lseek3");
	exit(10);
    }

    return size;
}

int
seekread(int fd, char *buf, unsigned size, unsigned where)
{
    off_t off;
    if (0) printf("seekread(%d, %p, %u, %u)\n", fd, buf, size, where);

    if (lseek(fd, where, SEEK_SET) != where)
    {
	perror("lseek");
	exit(10);
    }

    if (read(fd, buf, size) != size)
    {
	perror("read");
	exit(10);
    }

    if ((off = lseek(fd, 0, SEEK_CUR)) != where + size)
    {
	fprintf(stderr, "lseek said %ld not %u\n", off, where + size);
	exit(10);
    }

    return size;
}

int
cat(int out, int in)
{
    char buf[FW_BLOCKSIZE];
    int n;
    unsigned total = 0;

    while ((n = read(in, buf, sizeof buf)) > 0)
    {
	write(out, buf, n);
	total += n;
    }

    if (0) printf("cat() wrote %u bytes\n", total);
    return total;
}

int
fsize(int fd)
{
    struct stat st;

    if (fstat(fd, &st) == -1)
    {
	perror("stat()");
	return -1;
    }
    return st.st_size;
}
