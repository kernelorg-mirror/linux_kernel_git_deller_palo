#include "copy-pdc.h"
#include "ipl.h"
#include "stdarg.h"

void memdump(unsigned addr, unsigned size)
{
    unsigned *p = (unsigned *)addr;
    unsigned j = 0;
    if (size < 300)
    {
	mprintf("Memory dump starting at address 0x%x:\n", addr);
	while (size > 0)
	{
	    mprintf("%x ", *p);
	    p++;
	    size -= sizeof (unsigned);
	    if ((j++ & 7) == 0)
		mprintf("\n");
	}
	mprintf("\n");
    }
}

static void check_overwritten_IODC(unsigned dest)
{
    if (dest < (64 * 1024))
    {				/* if destination is in lower 64K, then */
	mprintf("Further messages disabled !\n");
	do_not_use_IODC = 1;	/*  we are not allowed to use IODC maymore !! */
    }
}

void fillmem(unsigned dest, unsigned n, char value)
{
    check_overwritten_IODC(dest);
    while (n != 0)
    {
	*((char *)dest) = value;
	dest++;
	n--;
    }
}

void movemem(const unsigned source, unsigned dest, unsigned n)
{
    register const char *f = (char *)source;
    register char *t = (char *)dest;

    check_overwritten_IODC(dest);

    while (n)
    {
	*t++ = *f++;
	n--;
    }
    /* mprintf("Moved %i bytes from 0x%x to 0x%x.\n",n,source,dest); */
}


/* compares strings and returns addr of token if they are equal, 
   otherwise it returns NULL ! */
char *my_strcmp(char *name1, char *name2, char token)
{
    while (*name1 && *name2)
    {
	if ((*name1 == token) && (*name2 == 0))
	    return name1;
	if ((token != 0) && (*name1 == 0) && (*name2 == 0))
	    return name1;
	if ((token != 0) && (*name1 == token) && (*name2 == token))
	    return name1;
	if (*name1 != *name2)
	    return 0;
	name1++;
	name2++;
    }

    return 0;
}

void my_strcpy(char *dest, char *src)
{
    --src;
    do
    {
	++src;
	*dest++ = *src;
    }
    while (*src);
}

void my_strcat(char *dest, char *src)
{
    /* go to end of 'dest' string */
    while (*dest != '\0')
        dest++;

    my_strcpy(dest, src);
}

void screwed(void)
{
    int i, j;
    mprintf("\n\nIt is now safe to reboot.\n");
    i = 0;
    while (1)
    {
	pdc_putc("|/-\\|/-\\"[i]);
	i = (i + 1) & 7;
	for (j = 0; j < (10 * PAGE0->mem_10msec); j++)
	    /*nothing */ ;
	pdc_putc('\b');
    }
}


/*
 * mprintf:
 * Miniature, 10-minute, printf-like function. It isn't pretty, elegant, or
 * efficient. It is meant only to be used during the bootstrap process.
 * Only simple forms of %c, %d, %x, %s are supported.
 */
void mprintf(char *s,...)
{
    int i, p;
    unsigned up;
    char c, buf[16], *cp;
    va_list ap;

    if (do_not_use_IODC)	/* were the IODC-Blocks (Console & BOOTDEV) destroyed ?? */
	return;			/* if yes, then return ! */

    va_start(ap, s);

    while ((c = *s++))
    {
	if (c == '%')
	{
	    switch (*s)
	    {
	    default:
		pdc_putc(c & 0x7f);
		break;

	    case 'd':
		p = va_arg(ap, int);
		if (p < 0)
		{
		    pdc_putc('-');
		    p = -p;
		}
		i = 0;
		do
		{
		    c = "0123456789"[p % 10];
		    p /= 10;
		    buf[i++] = c;
		}
		while (p);
		for (i = i - 1; i >= 0; i--)
		{
		    pdc_putc(buf[i]);
		}
		s++;
		break;

	    case 'x':
		up = va_arg(ap, unsigned int);
		for (i = 28; i >= 0; i -= 4)
		{
		    c = "0123456789ABCDEF"[(up >> i) & 0xf];
		    pdc_putc(c);
		}
		s++;
		break;

	    case 'c':
		p = va_arg(ap, int);
		pdc_putc(p & 0x7f);
		s++;
		break;

	    case 's':
		cp = va_arg(ap, char *);
		while ((c = *cp++))
		{
		    pdc_putc(c & 0x7f);
		}
		s++;

	    }
	} else
	{
	    pdc_putc(c);
	}
    }
    va_end(ap);
}

/*
 * Look for character 'c' within the first 'len' bytes of 's' returning
 * a pointer to 'c' if found else NULL.
 */
char *
nindex(char *s, char c, int len)
{
    while (len--)
    {
        if (*s++ == c)
	    return --s;
    }

    return 0;
}
