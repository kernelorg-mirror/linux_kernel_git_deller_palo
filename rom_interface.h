/*
 *-----------------------------------------------------------------------------
 *
 * Native PARISC/Linux Project (http://www.thepuffingroup.com/parisc)
 *
 * Description:
 * ROM interface (PDC and IODC) and "page zero" for PA-RISC 1.1 systems
 * or PA-RISC 2.0 systems in narrow mode.
 * I have not included every last detail of the ROM -- just barebones framework
 * to get booted.
 *
 * Original Author.: Jason Eckhardt (jle@cygnus.com)
 * Initial Revision: 1999-02-13
 *
 *-------------
 * Copyright (C) 1999 Jason L. Eckhardt (jle@cygnus.com)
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

#ifndef ___ROM_INTERFACE_H___
#define ___ROM_INTERFACE_H___

#include <asm/pdc.h>

extern int *iodc_retbuf;
extern char *iodc_dbuf;

char *enter_text( char *txt, int maxchars );
extern int bootdev_sread(char *, unsigned int, unsigned int);
extern void chassis_write(unsigned int, unsigned int);

#endif /*  ___ROM_INTERFACE_H___ */

