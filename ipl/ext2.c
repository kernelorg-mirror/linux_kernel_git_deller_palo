/* 
 * This file is subject to the terms and conditions of the GNU General Public
 * License.  See the file "COPYING" in the main directory of this archive
 * for more details.
 *
 * Copyright (C) Hewlett-Packard (Paul Bame) paul_bame@hp.com
 */
/*
 * This is a set of functions that provides minimal filesystem
 * functionality to the Linux bootstrapper.  All we can do is
 * open and seekread files... but that's all we need 8-)
 *
 * This file has been ported from the DEC 32-bit Linux version
 * by David Mosberger (davidm@cs.arizona.edu).
 */
#include <linux/types.h>

#ifndef BITS_PER_LONG
#ifndef __LP64__	/* never build this code LP64! */
#define BITS_PER_LONG 32
#endif
#endif

/* #undef __KERNEL__ */
#include <asm/byteorder.h>
#include <linux/ext2_fs.h>
#include <linux/i2o.h>		/* should be unnecessary -PB */
#include <linux/fs.h>
/* #define __KERNEL__ */

#include <linux/string.h>

#include "bootloader.h"

#define MAX_SUPPORTED_GROUPS	256		/* supports 2GB filesystem */
#define MAX_OPEN_FILES		4

extern struct bootfs ext2fs;

static struct ext2_super_block sb;
static struct ext2_group_desc gds[MAX_SUPPORTED_GROUPS];
static int ngroups = 0;
static int directlim;			/* Maximum direct blkno */
static int ind1lim;			/* Maximum single-indir blkno */
static int ind2lim;			/* Maximum double-indir blkno */
static int ptrs_per_blk;		/* ptrs/indirect block */
static char blkbuf[EXT2_MAX_BLOCK_SIZE];
static int cached_iblkno = -1;
static char iblkbuf[EXT2_MAX_BLOCK_SIZE];
static int cached_diblkno = -1;
static char diblkbuf[EXT2_MAX_BLOCK_SIZE];
static long dev = -1;
static long partition_offset;

struct ext2_inode *fd2inode[MAX_FD];

static struct inode_table_entry {
	struct	ext2_inode	inode;
	int			inumber;
	int			free;
	unsigned short		old_mode;
} inode_table[MAX_OPEN_FILES];

/* to work with existing palo I/O */
#define cons_read(dev, addr, length, seekptr) \
	seekread(dev, addr, length, seekptr)

#define inplace(xform, var) (var) = xform((var))

static void swapsb(struct ext2_super_block *sb)
{
    inplace(__le32_to_cpu, sb->s_inodes_count);
    inplace(__le32_to_cpu, sb->s_blocks_count);
    inplace(__le32_to_cpu, sb->s_r_blocks_count);
    inplace(__le32_to_cpu, sb->s_free_blocks_count);
    inplace(__le32_to_cpu, sb->s_free_inodes_count);
    inplace(__le32_to_cpu, sb->s_first_data_block);
    inplace(__le32_to_cpu, sb->s_log_block_size);
    inplace(__le32_to_cpu, sb->s_log_frag_size);
    inplace(__le32_to_cpu, sb->s_blocks_per_group);
    inplace(__le32_to_cpu, sb->s_frags_per_group);
    inplace(__le32_to_cpu, sb->s_inodes_per_group);
    inplace(__le32_to_cpu, sb->s_mtime);
    inplace(__le32_to_cpu, sb->s_wtime);

    inplace(__le16_to_cpu, sb->s_mnt_count);
    inplace(__le16_to_cpu, sb->s_max_mnt_count);
    inplace(__le16_to_cpu, sb->s_magic);
    inplace(__le16_to_cpu, sb->s_state);
    inplace(__le16_to_cpu, sb->s_errors);
    inplace(__le16_to_cpu, sb->s_minor_rev_level);

    inplace(__le32_to_cpu, sb->s_lastcheck);
    inplace(__le32_to_cpu, sb->s_checkinterval);
    inplace(__le32_to_cpu, sb->s_creator_os);
    inplace(__le32_to_cpu, sb->s_rev_level);

    inplace(__le16_to_cpu, sb->s_def_resuid);
    inplace(__le16_to_cpu, sb->s_def_resgid);

    inplace(__le32_to_cpu, sb->s_first_ino);

    inplace(__le16_to_cpu, sb->s_inode_size);
    inplace(__le16_to_cpu, sb->s_block_group_nr);

    inplace(__le32_to_cpu, sb->s_feature_compat);
    inplace(__le32_to_cpu, sb->s_feature_incompat);
    inplace(__le32_to_cpu, sb->s_feature_ro_compat);
    inplace(__le32_to_cpu, sb->s_algorithm_usage_bitmap);

    /* whew! */
}

static void swapgrp(struct ext2_group_desc *g)
{
    inplace(__le32_to_cpu, g->bg_block_bitmap);
    inplace(__le32_to_cpu, g->bg_inode_bitmap);
    inplace(__le32_to_cpu, g->bg_inode_table);

    inplace(__le16_to_cpu, g->bg_free_blocks_count);
    inplace(__le16_to_cpu, g->bg_free_inodes_count);
    inplace(__le16_to_cpu, g->bg_used_dirs_count);

}

static void swapino(struct ext2_inode *i)
{
	int n;

	inplace(__le16_to_cpu, i->i_mode);
	inplace(__le16_to_cpu, i->i_uid);
	inplace(__le32_to_cpu, i->i_size);
	inplace(__le32_to_cpu, i->i_atime);
	inplace(__le32_to_cpu, i->i_ctime);
	inplace(__le32_to_cpu, i->i_mtime);
	inplace(__le32_to_cpu, i->i_dtime);
	inplace(__le16_to_cpu, i->i_gid);
	inplace(__le16_to_cpu, i->i_links_count);
	inplace(__le32_to_cpu, i->i_blocks);
	inplace(__le32_to_cpu, i->i_flags);
	/* Don't know how to handle the unions right now -- ignore them */
#if 0
	union {
		struct {
			__u32  l_i_reserved1;
		} linux1;
		struct {
			__u32  h_i_translator;
		} hurd1;
		struct {
			__u32  m_i_reserved1;
		} masix1;
	} osd1;				/* OS dependent 1 */
#endif
	for (n = 0; n < EXT2_N_BLOCKS; n++) {
		inplace(__le32_to_cpu, i->i_block[n]);
	}
	inplace(__le32_to_cpu, i->i_generation);
	inplace(__le32_to_cpu, i->i_file_acl);
	inplace(__le32_to_cpu, i->i_dir_acl);
	inplace(__le32_to_cpu, i->i_faddr);
#if 0
	union {
		struct {
			__u8	l_i_frag;	/* Fragment number */
			__u8	l_i_fsize;	/* Fragment size */
			__u16	i_pad1;
			__u32	l_i_reserved2[2];
		} linux2;
		struct {
			__u8	h_i_frag;	/* Fragment number */
			__u8	h_i_fsize;	/* Fragment size */
			__u16	h_i_mode_high;
			__u16	h_i_uid_high;
			__u16	h_i_gid_high;
			__u32	h_i_author;
		} hurd2;
		struct {
			__u8	m_i_frag;	/* Fragment number */
			__u8	m_i_fsize;	/* Fragment size */
			__u16	m_pad1;
			__u32	m_i_reserved2[2];
		} masix2;
	} osd2;				/* OS dependent 2 */
#endif
}

static void swapde(struct ext2_dir_entry_2 *de)
{
    inplace(__le32_to_cpu, de->inode);
    inplace(__le16_to_cpu, de->rec_len);
}

/*
 * Initialize an ext2 partition starting at offset P_OFFSET; this is
 * sort-of the same idea as "mounting" it.  Read in the relevant
 * control structures and make them available to the user.  Returns 0
 * if successful, -1 on failure.
 */
int ext2_mount(long cons_dev, long p_offset, long quiet)
{
	long sb_block = 1;
	long sb_offset;
	long offset;
	int i;

	dev = cons_dev;
	partition_offset = p_offset;

	/* initialize the inode table */
	for (i = 0; i < MAX_OPEN_FILES; i++) {
		inode_table[i].free = 1;
		inode_table[i].inumber = 0;
	}
	
	/* seekread in the first superblock */
	sb_offset = sb_block * EXT2_MIN_BLOCK_SIZE;
	if (cons_read(dev, (char *)&sb, sizeof(sb), partition_offset + sb_offset)
	    != sizeof(sb))
	{
		printf("ext2 sb read failed\n");
		return -1;
	}
	
	if (__le16_to_cpu(sb.s_magic) != EXT2_SUPER_MAGIC) {
		if (!quiet) {
			printf("ext2_init: bad magic 0x%x\n", sb.s_magic);
		}
		return -1;
	}

	swapsb(&sb);

	ngroups = (sb.s_blocks_count + sb.s_blocks_per_group - 1)
	  / sb.s_blocks_per_group;
	if (ngroups > MAX_SUPPORTED_GROUPS) {
		printf("ext2_init: too many groups (%d): max is %d\n",
		       ngroups, MAX_SUPPORTED_GROUPS);
		return -1;
	}

	/*
	 * Calculate direct/indirect block limits for this file system
	 * (blocksize dependent):
	 */
	ext2fs.blocksize = EXT2_BLOCK_SIZE(&sb);
	if (0) printf("ext2 block size %d\r\n", ext2fs.blocksize);

	/* read in the group descriptors (immediately follows superblock) */
	/* on first ext2fs.blocksize-aligned block */

	/* this is the minimum offset it could be */
	offset = sb_offset + sizeof(sb);

	/* align to the next block boundary */
	offset = (offset + (ext2fs.blocksize - 1)) & ~(ext2fs.blocksize - 1);
	cons_read(dev, (char *)gds, ngroups * sizeof(struct ext2_group_desc),
		offset);

	for (i = 0; i < ngroups; i++)
	{
	    swapgrp(&gds[i]);
	}

	directlim = EXT2_NDIR_BLOCKS - 1;
	ptrs_per_blk = ext2fs.blocksize/sizeof(unsigned int);
	ind1lim = ptrs_per_blk + directlim;
	ind2lim = (ptrs_per_blk * ptrs_per_blk) + directlim;

	return 0;
}

static void printinode(const char *s, struct ext2_inode *ip)
{
    int i;

    printf("%s: inode %p mode 0%o uid %d gid %d size %d\r\n",
	s, ip, ip->i_mode, ip->i_uid, ip->i_gid, ip->i_size);

    for (i = 0; i < EXT2_NDIR_BLOCKS; i++)
    {
	printf("\tblock %d at %d (0x%x)\r\n", i, ip->i_block[i],
		ip->i_block[i]);
    }
}

/*
 * Read the specified inode from the disk and return it to the user.
 * Returns NULL if the inode can't be seekread...
 */
static struct ext2_inode *ext2_iget(int ino)
{
	int i;
	struct ext2_inode *ip;
	struct inode_table_entry *itp = 0;
	int group;
	long offset;


	ip = 0;
	for (i = 0; i < MAX_OPEN_FILES; i++) {
		if (inode_table[i].free) {
			itp = &inode_table[i];
			ip = &itp->inode;
			break;
		}
	}
	if (!ip) {
		printf("ext2_iget: no free inodes\n");
		return NULL;
	}

	group = ino / sb.s_inodes_per_group;
	offset = partition_offset + (gds[group].bg_inode_table * ext2fs.blocksize)
	  + (((ino-1) % sb.s_inodes_per_group) * sizeof(struct ext2_inode));
	if (cons_read(dev, (char *)ip, sizeof(struct ext2_inode), offset) 
	    != sizeof(struct ext2_inode))
	{
		printf("ext2_iget: seekread error\n");
		return NULL;
	}

	swapino(ip);
	if (0) printinode("iget", ip);

	itp->free = 0;
	itp->inumber = ino;
	itp->old_mode = ip->i_mode;

	return ip;
}


/*
 * Release our hold on an inode.  Since this is a seekread-only application,
 * don't worry about putting back any changes...
 */
static void ext2_iput(struct ext2_inode *ip)
{
	struct inode_table_entry *itp;

	/* Find and free the inode table slot we used... */
	itp = (struct inode_table_entry *)ip;

	itp->inumber = 0;
	itp->free = 1;
}


/*
 * Map a block offset into a file into an absolute block number.
 * (traverse the indirect blocks if necessary).  Note: Double-indirect
 * blocks allow us to map over 64Mb on a 1k file system.  Therefore, for
 * our purposes, we will NOT bother with triple indirect blocks.
 *
 * The "allocate" argument is set if we want to *allocate* a block
 * and we don't already have one allocated.
 */
static int ext2_blkno(struct ext2_inode *ip, int blkoff)
{
	unsigned int *lp;
	unsigned int *ilp;
	unsigned int *dlp;
	int blkno;
	int iblkno;
	int diblkno;
	long offset;

	ilp = (unsigned int *)iblkbuf;
	dlp = (unsigned int *)diblkbuf;
	lp = (unsigned int *)blkbuf;

	/* If it's a direct block, it's easy! */
	if (blkoff <= directlim) {
		return ip->i_block[blkoff];
	}

	/* Is it a single-indirect? */
	if (blkoff <= ind1lim) {
		iblkno = ip->i_block[EXT2_IND_BLOCK];

		if (iblkno == 0) {
			return 0;
		}

		/* Read the indirect block */
		if (cached_iblkno != iblkno) {
			offset = partition_offset + iblkno * ext2fs.blocksize;
			if (cons_read(dev, (char *)iblkbuf, ext2fs.blocksize, offset)
			    != ext2fs.blocksize)
			{
				printf("ext2_blkno: error on iblk seekread\n");
				return 0;
			}
			cached_iblkno = iblkno;
		}

		blkno = ilp[blkoff-(directlim+1)];
		inplace(__le32_to_cpu, blkno);

		return blkno;
	}

	/* Is it a double-indirect? */
	if (blkoff <= ind2lim) {
		/* Find the double-indirect block */
		diblkno = ip->i_block[EXT2_DIND_BLOCK];

		if (diblkno == 0) {
			return 0;
		}

		/* Read in the double-indirect block */
		if (cached_diblkno != diblkno) {
			offset = partition_offset + diblkno * ext2fs.blocksize;
			if (cons_read(dev, (char *)diblkbuf, ext2fs.blocksize, offset)
			    != ext2fs.blocksize)
			{
				printf("ext2_blkno: err reading dindr blk\n");
				return 0;
			}
			cached_diblkno = diblkno;
		}

		/* Find the single-indirect block pointer ... */
		iblkno = dlp[(blkoff - (ind1lim+1)) / ptrs_per_blk];
		inplace(__le32_to_cpu, iblkno);

		if (iblkno == 0) {
			return 0;
		}

		/* Read the indirect block */
    
		if (cached_iblkno != iblkno) {
			offset = partition_offset + iblkno * ext2fs.blocksize;
			if (cons_read(dev, (char *)iblkbuf, ext2fs.blocksize, offset)
			    != ext2fs.blocksize)
			{
				printf("ext2_blkno: err on iblk seekread\n");
				return 0;
			}
			cached_iblkno = iblkno;
		}

		/* Find the block itself. */
		blkno = ilp[(blkoff-(ind1lim+1)) % ptrs_per_blk];
		inplace(__le32_to_cpu, blkno);
		return blkno;
	}

	if (blkoff > ind2lim) {
		printf("ext2_blkno: block number too large: %d\n", blkoff);
		return 0;
	}
	return -1;
}

static int print_ext2_blkno(struct ext2_inode *ip, int blkoff)
{
    int r = ext2_blkno(ip, blkoff);
    if (Debug) printf("ext2_blkno(%p, blk %d) ==> %d\n",
	ip, blkoff, r);

    return r;
}


static int ext2_breadi(struct ext2_inode *ip, long blkno, long nblks,
		       char *buffer)
{
	long dev_blkno, ncontig, offset, nbytes, tot_bytes;

	if (Debug) printf("ext2_breadi(%p, %ld, %ld, %p)\r\n",
		ip, blkno, nblks, buffer);

	tot_bytes = 0;
	if ((blkno+nblks)*ext2fs.blocksize > ip->i_size)
		nblks = (ip->i_size + ext2fs.blocksize) / ext2fs.blocksize - blkno;

	if (Debug) printf("nblks = %ld\r\n", nblks);
	while (nblks) {
		/*
		 * Contiguous reads are a lot faster, so we try to group
		 * as many blocks as possible:
		 */
		ncontig = 0; nbytes = 0;
		dev_blkno = print_ext2_blkno(ip, blkno);
		if (Debug) printf("dev_blkno = %ld\r\n", dev_blkno);
		do {
			++blkno; ++ncontig; --nblks;
			nbytes += ext2fs.blocksize;
		} while (nblks &&
			 print_ext2_blkno(ip, blkno) == dev_blkno + ncontig);

		if (Debug) printf("dev_blkno = %ld\r\n", dev_blkno);

		if (dev_blkno == 0) {
			/* This is a "hole" */
			memset(buffer, 0, nbytes);
		} else {
			/* Read it for real */
			offset = partition_offset + dev_blkno*ext2fs.blocksize;
			if (cons_read(dev, buffer, nbytes, offset)
			    != nbytes)
			{
				printf("ext2_bread: seekread error\n");
				return -1;
			}

			if (Debug) blockprint(offset, buffer, 128);
		}
		buffer    += nbytes;
		tot_bytes += nbytes;
	}
	return tot_bytes;
}


/* symlink handling.
 * This is crude - whenever we find a symlink we replace the path component
 * with the link value, and the restart from the beginning of the path.
 * That is correct for absolute links, but inefficient for relative links.
 * Absolute links will only work if /boot is on the root filesystem.
 * Only copes with fast links (link is less that 60 chars, so is stored
 * in the inode).
 */

static int resolve_symlink(char *name, int offset, int ino)
{
	char *tail, *p, buf[256];
	int l, bufi;
	struct ext2_inode *lnk_inode;

	lnk_inode = ext2_iget(ino);
	if (!lnk_inode) {
		printf("Unable to get inode %d\r\n", ino);
		return -1;
	}

	/* byteswap the symlink value! */
	for (l = 0; l < EXT2_N_BLOCKS; l++)
		inplace(__le32_to_cpu, lnk_inode->i_block[l]);

	/* set tail to reference the section of path after the symlink */
	tail = name + offset;
	while (*tail && *tail != '/')
		tail++;

	/* If the link is absolute we can ignore anything before this
	 * component of the path.
	 */
	p = (char *)lnk_inode->i_block;
	if (*p != '/') {
		/* copy section before symlink to local buffer, restoring '/'s that
		 * have been overwritten by strtok() in ext2_namei().
		 */
		for (bufi = 0; bufi < offset; bufi++) {
			if ((buf[bufi] = name[bufi]) == '\0')
				buf[bufi] = '/';
		}
	}
	else
		bufi = 0;

	/* Append the resolved link to the new buffer */

	l = strlen(p);
	if (bufi + l > 255)
		goto overrun;
	memcpy(buf + bufi, p, l);
	bufi += l;

	/* Append the path tail to the resolved link */
	l = strlen(tail);
	if (bufi + l > 255)
		goto overrun;
	memcpy(buf + bufi, tail, l);
	bufi += l;

	ext2_iput(lnk_inode);

	memcpy(name, buf, bufi);
	name[bufi] = '\0';

	return 0;

overrun:
	ext2_iput(lnk_inode);
	printf("Resolved symlink is too long\r\n");
	while(1)
		;
}


/* Older ext2 file systems didn't keep the filetype in the dentry.
 * Unfortunately early parisc installs created old-style file systems,
 * so we have to cope.  Only worrry about symlinks for now.
 */

static int update_file_type(struct ext2_dir_entry_2 *dp, int ino)
{
	struct ext2_inode *inode;

	inode = ext2_iget(ino);
	if (!inode) {
		printf("Unable to get inode %d\r\n", ino);
		return -1;
	}
	if (S_ISLNK(inode->i_mode))
		dp->file_type = EXT2_FT_SYMLINK;
	ext2_iput(inode);

	return 0;
}


static struct ext2_inode *ext2_namei(const char *name)
{
	char namebuf[256];
	char *component;
	struct ext2_inode *dir_inode;
	struct ext2_dir_entry_2 *dp;
	int next_ino;

	/* squirrel away a copy of "namebuf" that we can modify: */
	strcpy(namebuf, name);

restart:
	printf("Opening %s\r\n", namebuf);

	/* start at the root: */
	dir_inode = ext2_iget(EXT2_ROOT_INO);
	if (!dir_inode)
	  return NULL;

	component = strtok(namebuf, "/");
	while (component) {
		int blockoffset, component_length;
		unsigned diroffset;
		/*
		 * Search for the specified component in the current
		 * directory inode.
		 */
		next_ino = -1;

		component_length = strlen(component);
		diroffset = 0;
		while (diroffset < dir_inode->i_size) {
			blockoffset = 0;
			if (ext2_breadi(dir_inode,
					diroffset / ext2fs.blocksize, 1,
					blkbuf)
			    < 0)
			{
				return NULL;
			}
			while (blockoffset < ext2fs.blocksize) {
				dp = (struct ext2_dir_entry_2 *)
				  (blkbuf + blockoffset);
				swapde(dp);
				if ((dp->name_len == component_length) &&
				    (strncmp(component, dp->name,
					     component_length) == 0))
				{
					/* Found it! */
					next_ino = dp->inode;
					if (dp->file_type == EXT2_FT_UNKNOWN)
						update_file_type(dp, next_ino);
					if (dp->file_type == EXT2_FT_SYMLINK &&
							resolve_symlink(namebuf, component - namebuf, next_ino) == 0) {
						ext2_iput(dir_inode);
						goto restart;
					}
					break;
				}
				/* Go to next entry in this block */
				blockoffset += dp->rec_len;
			}
			if (next_ino >= 0) {
				break;
			}

			/*
			 * If we got here, then we didn't find the
			 * component.  Try the next block in this
			 * directory...
			 */
			diroffset += ext2fs.blocksize;
		}

		/*
		 * At this point, we're done with this directory whether
		 * we've succeeded or failed...
		 */
		ext2_iput(dir_inode);

		/*
		 * If next_ino is negative, then we've failed (gone
		 * all the way through without finding anything)
		 */
		if (next_ino < 0) {
			return NULL;
		}

		/*
		 * Otherwise, we can get this inode and find the next
		 * component string...
		 */
		dir_inode = ext2_iget(next_ino);
		if (!dir_inode)
		  return NULL;

		component = strtok(NULL, "/");
	}

	/*
	 * If we get here, then we got through all the components.
	 * Whatever we got must match up with the last one.
	 */
	return dir_inode;
}


/*
 * Read block number "blkno" from the specified file.
 */
static int ext2_bread(int fd, long blkno, long nblks, char *buffer)
{
	struct ext2_inode * ip;
	ip = &inode_table[fd].inode;
	return ext2_breadi(ip, blkno, nblks, buffer);
}

static int ext2_read(int fd, char *buf, unsigned count, unsigned devaddr)
{
	struct ext2_inode * ip;
	ip = fd2inode[fd];

	if (Debug) printf("ext2_read(%d, 0x%p, %d, %d)\r\n",
		fd, buf, count, devaddr);

	return ext2_breadi(ip,
		devaddr / ext2fs.blocksize,
		count / ext2fs.blocksize,
		buf);
}

static void ext2_describe(int fd, int *bufalign,
                                int *blocksize)
{
    describe(dev, bufalign, blocksize);
    if (blocksize != 0)
	*blocksize = ext2fs.blocksize;
}

int ext2_open(const char *filename)
{
	struct ext2_inode * ip;
	int fd = -1;

	ip = ext2_namei(filename);
	if (ip) {
		fd = fileio_open(ext2_describe, ext2_read);
		if (fd >= 0)
		{
		    fd2inode[fd] = ip;
		}
	}

	return fd;
}


static void ext2_close(int fd)
{
	ext2_iput(&inode_table[fd].inode);
}


struct bootfs ext2fs = {
	0 /* FS_EXT2 */, 0,
	ext2_mount,
	ext2_open,  ext2_bread,  ext2_close
};
/* $Id: ext2.c,v 1.5 2000/09/21 16:47:48 bame Exp $ */
