/*
 *-----------------------------------------------------------------------------
 *
 * Native PARISC/Linux Project (http://www.thepuffingroup.com/parisc)
 *
 * Description:
 * Various definitions needed by IPL.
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
 *
 *-----------------------------------------------------------------------------
 */

#ifndef ___IPL_H___
#define ___IPL_H___

#include <asm/cache.h>

#define IPL_DEBUG

extern void mprintf(char *, ...);

#endif /* ___IPL_H___ */

