#include <stdio.h>
#include <sys/time.h>
#include <assert.h>
#include "copy-of-som.h"

/* You'll need "copy-of-som.h" to compile this.  If you don't have it,
 * grab a copy from include/linux/som.h and remove the #include directive.
 *
 *
 * Enjoy,
 *
 *				-Paul Bame
 */

int
copyallout(FILE *in, FILE *out, int where, int checksum)
{
    int c, word;

    fseek(in, where, SEEK_SET);
    while (fread(&word, sizeof word, 1, in) == 1)
    {
	fwrite(&word, sizeof word, 1, out);

	checksum += word;
    }

    return checksum;
}


int
copyout(FILE *in, FILE *out, int where, int length, int checksum)
{
    int i, c, word;

    fseek(in, where, SEEK_SET);
    for (i = length; i -= 4; )
    {
	putc(c = getc(in), out);
	word = c << 24;

	putc(c = getc(in), out);
	word |= c << 16;

	putc(c = getc(in), out);
	word |= c << 8;

	putc(c = getc(in), out);
	word |= c << 0;

	checksum += word;
    }

    return checksum;
}

int
main(int argc, char *argv[])
{
    FILE *in, *out;
    struct som_hdr sh;
    struct som_exec_auxhdr aux;
    int checksum;

    if (argc != 3)
    {
	fprintf(stderr, "Usage: %s <SOM-vmlinux> destinateion-file-name\n", argv[0]);
	return 2;
    }

    if ((in = fopen(argv[1], "rb")) == NULL)
    {
	perror(argv[1]);
	return 3;
    }

    if ((out = fopen(argv[2], "wb")) == NULL)
    {
	perror(argv[2]);
	return 3;
    }

    /* read the SOM header */
    fread(&sh, sizeof sh, 1, in);

    /* read the aux header */
    fseek(in, sh.aux_header_location, SEEK_SET);
    fread(&aux, sizeof aux, 1, in);

    fprintf(stderr, "text %d bytes, data %d bytes\n",
	aux.exec_tsize, aux.exec_dsize);
#if 1
    checksum = copyallout(in, out, aux.exec_tfile, 0);
#else
    fprintf(stderr, "seek ptr 1 %d mod 2k = %d\n", ftell(out),
	ftell(out) % 2048);
    checksum = copyout(in, out, aux.exec_tfile, aux.exec_tsize, 0);
    fprintf(stderr, "seek ptr 2 %d mod 2k = %d\n", ftell(out),
	ftell(out) % 2048);
    checksum = copyout(in, out, aux.exec_dfile, aux.exec_dsize, checksum);
#endif

    fprintf(stderr, "seek ptr at %d mod 2k = %d\n", ftell(out),
	ftell(out) % 2048);
    /* pad to 2k length */
    while ((ftell(out) % 2048) != 2044)
	putc(0, out);
    fprintf(stderr, "seek ptr now %d mod 2k = %d\n", ftell(out),
	ftell(out) % 2048);
    checksum = -checksum;
    fwrite(&checksum, sizeof checksum, 1, out);

    printf("ipl_length=%d;\n", ftell(out));
    fclose(out);

    /* Be sure to track down other uses of this magic constant!!!!! */
    printf("ipl_entry=%d;\n", aux.exec_entry - 0x500000);

    fclose(in);
    return 0;
}
