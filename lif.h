
/*
 *-----------------------------------------------------------------------------
 *
 * Native PARISC/Linux Project (http://www.thepuffingroup.com/parisc)
 *
 * Description:
 * LIF header and directory structures.
 *
 * Original Author.: Jason Eckhardt (jason@equator.com)
 * Initial Revision: 1999-02-13
 * 
 *-------------
 * Copyright (C) 1999 Jason L. Eckhardt (jason@equator.com)
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *-------------
 *-----------------------------------------------------------------------------
 */

#define LIF_SECTOR_SIZE     256

#define LIF_MAGIC 0x8000

typedef struct {
    unsigned short lifmagic;
    char name[6];           /* LIF volume name */
    int dir_start;          /* Start of directory (sector) */
    unsigned char XXX0[4];
    int dir_size;           /* Max size of directory (sectors?) */
    char XXX1[16];
    char date[6];           /* Non-Y2K compliant date */
    unsigned char XXX2[198];
    int ipl_addr;           /* IPL addr (from start of media, 2KB aligned) */
    int ipl_size;           /* IPL size (Multiple of 2KB and <= 256KB) */
    int ipl_entry;          /* IPL entry point */
    unsigned char XXX3[4];
} lif_image;

typedef struct {
    char name[10];          /* File name */
    short type;             /* File type */
    int start;              /* Start sector */
    int len;                /* Length (sectors) */
    char date[6];           /* Non-Y2K compliant date */
    char XXX[6];            /*  */
} lif_entry;


