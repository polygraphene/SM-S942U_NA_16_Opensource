/* SPDX-License-Identifier: GPL-2.0 */
/*
 * fs/f2fs/lfo.c
 *
 * Copyright (c) 2025 Samsung Electronics Co., Ltd.
 *             http://www.samsung.com/
 */

#ifndef _LINUX_F2FS_LFO_H
#define _LINUX_F2FS_LFO_H

#include <linux/spinlock.h>
#include <linux/rwsem.h>

typedef u32 block_t;

#define LFO_I(sbi)	((struct f2fs_lfo_info *)((struct f2fs_sb_info *)sbi)->lfo_info)

enum {
	LFO_LEVEL_NONE,		/* normal file (disable LFO) */
	LFO_LEVEL_LOW,		/* allocate at least in section units contiguously */
	LFO_LEVEL_MID,		/* allocate as contiguously as possible */
	LFO_LEVEL_HIGH,		/* allocate all blocks contiguously */
	LFO_LEVEL_MAX,
};

/* LFO ondisk flags */
#define F2FS_LFO_DEFRAGMENT_FL		0x00000001	/* data is in the LFO area due to defrag */
#define F2FS_LFO_CONCRETE_FL		0x00000002	/* contiguously located in the LFO area */

/* LFO in-memory flags */
#define LFOI_FLAG_DEFRAGMENTING		0x00000001	/* defragmentation in progress */

#define LFO_SIZE		(10UL * 1024 * 1024 * 1024)	/* 10 GiB */
#define LFO_MIG_THRESHOLD	(9)

struct lfo_sec_extent {
	unsigned int ofs;
	unsigned int len;
};

struct lfo_inode_info {
	unsigned int version;
	unsigned int flags;
	unsigned int level;
	unsigned int mig_count;
	u32 m_flags;
};

struct f2fs_lfo_info {
	bool enable_alloc;			/* LFO allocation is enabled or not */
	block_t start_blkaddr;			/* start block address of LFO contiguous region */
	block_t end_blkaddr;			/* end block address of LFO contiguous region */
	unsigned int nr_secs;			/* # of LFO sections */
	unsigned int nr_free_secs;		/* # of free sections in LFO contiguous region */
	unsigned int abort;			/* forcibly aborting the LFO defragmentation */
	spinlock_t lock;			/* protect lfo_info */
	struct rw_semaphore curseg_rwsem;	/* protect LFO allocation sequence */
};

#endif /* _LINUX_F2FS_LFO_H */
