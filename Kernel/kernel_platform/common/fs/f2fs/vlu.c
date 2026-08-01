// SPDX-License-Identifier: GPL-2.0
/*
 * fs/f2fs/vlu.c
 *
 * Copyright (c) 2025 Samsung Electronics Co., Ltd.
 *             http://www.samsung.com/
 */
#include <linux/bits.h>
#include <linux/fs.h>
#include <linux/f2fs_fs.h>
#include <linux/stat.h>
#include <linux/writeback.h>
#include <linux/blkdev.h>
#include <linux/falloc.h>
#include <linux/types.h>
#include <linux/compat.h>
#include <linux/uaccess.h>
#include <linux/mount.h>
#include <linux/pagevec.h>
#include <linux/uio.h>
#include <linux/uuid.h>
#include <linux/file.h>
#include <linux/nls.h>
#include <linux/sched/signal.h>
#include <linux/fileattr.h>
#include <linux/fadvise.h>
#include <linux/iomap.h>
#ifdef CONFIG_F2FS_FS_VLU_USER_TEST
#include <linux/bitmap.h>
#endif

#include "f2fs.h"
#include "node.h"
#include "segment.h"
#include "xattr.h"
#include "acl.h"
#include "gc.h"
#include "iostat.h"
#include <trace/events/f2fs.h>
#include <uapi/linux/f2fs.h>

#ifdef CONFIG_F2FS_FS_VLU_USER_TEST
#define vlu_debug(sbi, fmt, ...)		\
	f2fs_debug(sbi, "[VLU] %s:%d: " fmt, __func__, __LINE__, ##__VA_ARGS__)
#else
#define vlu_debug(sbi, fmt, ...)
#endif

static DEFINE_MUTEX(vlu_mutex);

#ifndef CONFIG_F2FS_FS_VLU_USER_TEST
static bool test_kernel_ptr(unsigned long addr)
{
	void *ptr = (void *) addr;
	char buf;

	if (!addr)
		return false;

	if (!IS_ENABLED(CONFIG_ALTERNATE_USER_ADDRESS_SPACE) &&
			access_ok((void __user *) ptr, 1)) {
		return false;
	}

	if (get_kernel_nofault(buf, ptr))
		return false;

	return true;
}
#endif

/* Check whether ready to configure VLU feature */
int f2fs_sec_vlu_prepare(struct file *filp, unsigned long arg)
{
	struct inode *inode = file_inode(filp);
	struct f2fs_sb_info *sbi = F2FS_I_SB(inode);
	int ret = 0;

#ifdef CONFIG_F2FS_FS_VLU_USER_TEST
	if (!current->mm) {
		ret = -EPERM;
		goto out;
	}
#else
	/*
	 * Do not allow for user process adjusting VLU configure
	 * Only kworker from VLU manager can manipulate this
	 */
	if (current->mm) {
		ret = -EPERM;
		goto out;
	}

	if (!test_kernel_ptr(arg)) {
		ret = -EFAULT;
		goto out;
	}
#endif

	if (!capable(CAP_SYS_ADMIN)) {
		ret = -EPERM;
		goto out;
	}

	if (f2fs_readonly(sbi->sb)) {
		ret = -EROFS;
		goto out;
	}

	if (unlikely(is_sbi_flag_set(sbi, SBI_CP_DISABLED))) {
		ret = -EINVAL;
		goto out;
	}

	if (!f2fs_hw_support_discard(F2FS_SB(sbi->sb)) ||
			!test_opt(sbi, DISCARD)) {
		ret = -EOPNOTSUPP;
		goto out;
	}

	if (is_sbi_flag_set(sbi, SBI_NEED_FSCK)) {
		ret = -EFSCORRUPTED;
		goto out;
	}

	if (inode->i_ino != F2FS_ROOT_INO(sbi))
		ret = -EINVAL;
out:
	if (ret)
		f2fs_err(sbi, "%s(%d) Failed to configure VLU(%d)",
				__func__, __LINE__, ret);
	return ret;
}

int f2fs_sec_vlu_enable(struct file *filp)
{
	struct inode *inode = file_inode(filp);
	struct f2fs_sb_info *sbi = F2FS_I_SB(inode);
	struct f2fs_vlu_info *vlu_info;
	unsigned int sec_bitmap_size;
	int ret;

	ret = mnt_want_write_file(filp);
	if (ret)
		return ret;

	mutex_lock(&vlu_mutex);
	if (sbi->vlu_info) {
		ret = -EBUSY;
		goto vlu_unlock;
	}

	vlu_info = f2fs_kzalloc(sbi, sizeof(struct f2fs_vlu_info), GFP_KERNEL);
	if (!vlu_info) {
		ret = -ENOMEM;
		f2fs_err(sbi, "%s(%d) failed to allocate vlu_info(%d)",
				__func__, __LINE__, ret);
		goto vlu_unlock;
	}

	sec_bitmap_size = f2fs_bitmap_size(MAIN_SECS(sbi));
	vlu_info->vlu_secmap = f2fs_kvzalloc(sbi, sec_bitmap_size, GFP_KERNEL);
	if (!vlu_info->vlu_secmap) {
		ret = -ENOMEM;
		f2fs_err(sbi, "%s(%d) failed to allocate vlu_info bitmap(%d)",
				__func__, __LINE__, ret);
		kfree(vlu_info);
		goto vlu_unlock;
	}

	vlu_info->vlu_sections = 0;
	vlu_info->vlu_bytes = 0;
	vlu_info->vlu_last_secno = 0;
	sbi->vlu_info = vlu_info;

	spin_lock(&sbi->stat_lock);
	sbi->current_reserved_blocks -= sbi->sec_vlu_reserved_blocks;
	sbi->sec_vlu_reserved_blocks = 0;
	spin_unlock(&sbi->stat_lock);

vlu_unlock:
	mutex_unlock(&vlu_mutex);
	mnt_drop_write_file(filp);
	if (!ret)
		f2fs_update_time(sbi, REQ_TIME);

	return ret;
}

int f2fs_sec_vlu_disable(struct file *filp)
{
	struct inode *inode = file_inode(filp);
	struct f2fs_sb_info *sbi = F2FS_I_SB(inode);
	struct free_segmap_info *free_i = FREE_I(sbi);
	struct f2fs_vlu_info *vlu_info;
	unsigned int secno = 0, segno;
	int ret, i;

	ret = mnt_want_write_file(filp);
	if (ret)
		return ret;

	mutex_lock(&vlu_mutex);
	vlu_info = sbi->vlu_info;
	if (!vlu_info) {
		ret = -EINVAL;
		f2fs_err(sbi, "%s(%d) has been already disabled(%d)",
				__func__, __LINE__, ret);
		goto vlu_unlock;
	}

	spin_lock(&free_i->segmap_lock);
	if (!vlu_info->vlu_sections) {
		spin_unlock(&free_i->segmap_lock);
		vlu_debug(sbi, "There is no reserved section for VLU");
		goto vlu_info_free;
	}

	while (1) {
		secno = find_next_bit(vlu_info->vlu_secmap, MAIN_SECS(sbi),
				secno);
		if (secno >= MAIN_SECS(sbi))
			break;

		vlu_debug(sbi, "reserved secno: %u", secno);

		for (i = 0; i < SEGS_PER_SEC(sbi); i++) {
			segno = GET_SEG_FROM_SEC(sbi, secno) + i;
			__set_free_locked(sbi, segno);
			vlu_debug(sbi, "reserved segno: %u", segno);
		}
		clear_bit(secno, vlu_info->vlu_secmap);
		vlu_info->vlu_sections--;
		vlu_info->vlu_bytes -= BYTES_PER_SEC(sbi);
	}
	spin_unlock(&free_i->segmap_lock);

	spin_lock(&sbi->stat_lock);
	sbi->current_reserved_blocks -= sbi->sec_vlu_reserved_blocks;
	sbi->sec_vlu_reserved_blocks = 0;
	spin_unlock(&sbi->stat_lock);

vlu_info_free:
	sbi->vlu_info = NULL;
	kvfree(vlu_info->vlu_secmap);
	kfree(vlu_info);

vlu_unlock:
	mutex_unlock(&vlu_mutex);
	mnt_drop_write_file(filp);
	if (!ret)
		f2fs_update_time(sbi, REQ_TIME);

	return ret;
}

void f2fs_sec_vlu_destroy(struct f2fs_sb_info *sbi)
{
	mutex_lock(&vlu_mutex);

	if (sbi->vlu_info) {
		if (sbi->vlu_info->vlu_sections) {
			vlu_debug(sbi, "Destroying VLU without disable: sections=%u, bytes=%llu, reserved_blocks=%u",
				(unsigned int)sbi->vlu_info->vlu_sections,
				(unsigned long long)sbi->vlu_info->vlu_bytes,
				(unsigned int)sbi->sec_vlu_reserved_blocks);
		}
		kvfree(sbi->vlu_info->vlu_secmap);
		kfree(sbi->vlu_info);
		sbi->vlu_info = NULL;
	}

	mutex_unlock(&vlu_mutex);
}

static int f2fs_sec_vlu_capacity_check(struct inode *inode,
		u64 delta_bytes, bool is_reserve)
{
	struct f2fs_sb_info *sbi = F2FS_I_SB(inode);
	struct f2fs_vlu_info *vlu_info = sbi->vlu_info;

	if (delta_bytes % BYTES_PER_SEC(sbi))
		return -EINVAL;

	if ((u64)vlu_info->vlu_sections * BYTES_PER_SEC(sbi) != vlu_info->vlu_bytes)
		return -EFSCORRUPTED;

#ifdef CONFIG_F2FS_FS_VLU_USER_TEST
	if (bitmap_weight(vlu_info->vlu_secmap, MAIN_SECS(sbi)) != vlu_info->vlu_sections) {
		f2fs_err(sbi, "VLU section count mismatch: bitmap bits %d != sections %d",
				bitmap_weight(vlu_info->vlu_secmap, MAIN_SECS(sbi)),
				vlu_info->vlu_sections);
		BUG();
	}
#endif

	if (is_reserve) {
		/* Reserve VLU */
		if (vlu_info->vlu_bytes + delta_bytes > F2FS_SEC_VLU_MAXSIZE)
			return -EFBIG;
	} else {
		/* Release VLU */
		if (vlu_info->vlu_bytes < delta_bytes) {
			vlu_debug(sbi, "Release requested bytes is %llu, but VLU has only %llu",
					delta_bytes, vlu_info->vlu_bytes);
			return -EINVAL;
		}
	}

	return 0;
}

static unsigned long vlu_find_last_zero_bit(const unsigned long *addr,
		unsigned long size, unsigned long offset)
{
	unsigned long val, bit_offset, found;
	unsigned long idx = (size - 1) / BITS_PER_LONG;
	unsigned long start_idx = offset / BITS_PER_LONG;

	if (size == 0 || offset >= size)
		return size;

	for (; idx >= start_idx; idx--) {
		val = ~addr[idx];

		if (idx == start_idx) {
			bit_offset = offset % BITS_PER_LONG;
			val &= GENMASK(BITS_PER_LONG - 1, bit_offset);
		}

		if (idx == (size - 1) / BITS_PER_LONG)
			val &= BITMAP_LAST_WORD_MASK(size);

		if (val) {
			found = idx * BITS_PER_LONG + __fls(val);
			return (found < size) ? found : size;
		}
	}
	return size;
}

//TODO: RESIZE EINVAL return
//if vlu enabled....
int f2fs_sec_vlu_reserve(struct file *filp, u64 vlu_reserve_bytes)
{
	struct inode *inode = file_inode(filp);
	struct f2fs_sb_info *sbi = F2FS_I_SB(inode);
	struct free_segmap_info *free_i = FREE_I(sbi);
	struct f2fs_vlu_info *vlu_info;
#ifdef CONFIG_F2FS_LFO
	struct f2fs_lfo_info *lfo_info = LFO_I(sbi);
#endif
	unsigned int reserve_secs, secno = 0, segno;
	struct f2fs_gc_control gc_control = { .victim_segno = NULL_SEGNO,
		.init_gc_type = FG_GC,
		.should_migrate_blocks = false,
		.err_gc_skipped = true,
		.nr_free_secs = 0 };
	struct fstrim_range range;
	block_t available_block_count;
	u64 request_bytes = vlu_reserve_bytes;
	int ret, i;

	f2fs_balance_fs(sbi, true);

	mutex_lock(&vlu_mutex);
	vlu_info = sbi->vlu_info;
	if (!vlu_info) {
		ret = -EINVAL;
		f2fs_err(sbi, "%s(%d) has been disabled, should enable VLU first",
				__func__, __LINE__);
		goto vlu_unlock;
	}

	spin_lock(&sbi->stat_lock);
	available_block_count = sbi->user_block_count
		- valid_user_blocks(sbi)
		- sbi->current_reserved_blocks;
	if (available_block_count <
			((request_bytes >> sbi->log_blocksize) +
			 F2FS_OPTION(sbi).root_reserved_blocks)) {
		spin_unlock(&sbi->stat_lock);

		vlu_debug(sbi, "Allocate requested bytes is %llu,""but available blocks are %lu, current_reserved_blocks: %lu",
				vlu_reserve_bytes,
				(unsigned long)available_block_count,
				(unsigned long)sbi->current_reserved_blocks);
		ret = -ENOSPC;
		goto vlu_unlock;
	}
	spin_unlock(&sbi->stat_lock);

next_alloc:
	ret = f2fs_sec_vlu_capacity_check(inode, vlu_reserve_bytes,
			true /* is_reserve */);
	if (ret)
		goto vlu_unlock;

	reserve_secs = div_u64(vlu_reserve_bytes, BYTES_PER_SEC(sbi));
	if (reserve_secs == 0) {
		vlu_debug(sbi, "No need to reserve more section");
		goto vlu_unlock;
	}

	if (has_not_enough_free_secs(sbi, 0, reserve_secs)) {
		f2fs_down_write(&sbi->gc_lock);
		stat_inc_gc_call_count(sbi, FOREGROUND);
		ret = f2fs_gc(sbi, &gc_control);
		if (ret) {
			vlu_debug(sbi, "gc has failed with err=%d", ret);
			goto vlu_unlock;
		}
	}

	spin_lock(&sbi->stat_lock);
	available_block_count = sbi->user_block_count
		- valid_user_blocks(sbi)
		- sbi->current_reserved_blocks;
	if (available_block_count >
			BLKS_PER_SEC(sbi) + F2FS_OPTION(sbi).root_reserved_blocks) {
		sbi->sec_vlu_reserved_blocks += BLKS_PER_SEC(sbi);
		sbi->current_reserved_blocks += BLKS_PER_SEC(sbi);
	} else {
		spin_unlock(&sbi->stat_lock);

		vlu_debug(sbi, "Allocate requested bytes is %llu, but available blocks are %lu, current_reserved_blocks: %lu",
				vlu_reserve_bytes,
				(unsigned long)available_block_count,
				(unsigned long)sbi->current_reserved_blocks);
		ret = -ENOSPC;
		goto vlu_unlock;
	}
	spin_unlock(&sbi->stat_lock);

	f2fs_lock_op(sbi);
#ifdef CONFIG_F2FS_LFO
	spin_lock(&lfo_info->lock);
#endif
	spin_lock(&free_i->segmap_lock);

	/* Allocate dyndata first in reverse order to improve FS shrink time */
	if (sbi->pin_guaranteed_blkaddr) {
		secno = vlu_find_last_zero_bit(free_i->free_secmap, MAIN_SECS(sbi),
				GET_SECNO(sbi, sbi->pin_guaranteed_blkaddr));
	} else {
		secno = find_next_zero_bit(free_i->free_secmap, MAIN_SECS(sbi),
				vlu_info->vlu_last_secno);
#ifdef CONFIG_F2FS_LFO
		if (f2fs_is_lfo_sec(sbi, secno)) {
			secno = find_next_zero_bit(free_i->free_secmap, MAIN_SECS(sbi),
					GET_SECNO(sbi, lfo_info->end_blkaddr));
		}
#endif
	}
	if (secno >= MAIN_SECS(sbi)) {
		secno = find_first_zero_bit(free_i->free_secmap,
				MAIN_SECS(sbi));
#ifdef CONFIG_F2FS_LFO
		if (f2fs_is_lfo_sec(sbi, secno)) {
			secno = find_next_zero_bit(free_i->free_secmap, MAIN_SECS(sbi),
					GET_SECNO(sbi, lfo_info->end_blkaddr));
		}
#endif
		if (secno >= MAIN_SECS(sbi)) {
			spin_unlock(&free_i->segmap_lock);
#ifdef CONFIG_F2FS_LFO
			spin_unlock(&lfo_info->lock);
#endif
			f2fs_unlock_op(sbi);
			f2fs_err(sbi, "%s(%d) origin vlu_bytes: %llu, vlu_reserve_bytes: %llu, vlu_sections: %u",
					__func__, __LINE__, vlu_info->vlu_bytes,
					vlu_reserve_bytes, vlu_info->vlu_sections);
			ret = -EFSCORRUPTED;
			goto vlu_unlock;
		}
	}

	vlu_debug(sbi, "Candidate secno: %u", secno);
	for (i = 0; i < SEGS_PER_SEC(sbi); i++) {
		segno = GET_SEG_FROM_SEC(sbi, secno) + i;
		__set_inuse(sbi, segno);
		vlu_debug(sbi, "reserve segno: %u", segno);
	}

#ifdef CONFIG_F2FS_FS_VLU_USER_TEST
	if (test_and_set_bit(secno, vlu_info->vlu_secmap)) {
		f2fs_err(sbi, "%s(%d) already vlu section secno: %u, vlu_sections: %u", __func__, __LINE__, secno, vlu_info->vlu_sections);
		BUG();
	}
#else
	set_bit(secno, vlu_info->vlu_secmap);
#endif

	vlu_info->vlu_last_secno = secno;
	vlu_info->vlu_sections++;
	vlu_info->vlu_bytes += BYTES_PER_SEC(sbi);
	vlu_reserve_bytes -= BYTES_PER_SEC(sbi);
	spin_unlock(&free_i->segmap_lock);
#ifdef CONFIG_F2FS_LFO
	spin_unlock(&lfo_info->lock);
#endif
	f2fs_unlock_op(sbi);

#ifdef CONFIG_F2FS_FS_VLU_USER_TEST
	if (bitmap_weight(vlu_info->vlu_secmap, MAIN_SECS(sbi)) != vlu_info->vlu_sections) {
		f2fs_err(sbi, "VLU reserve: section count mismatch after update");
		BUG();
	}
#endif

	/* Guarantee for this section to be erased */
	range.start = F2FS_BLK_TO_BYTES(START_BLOCK(sbi, secno * sbi->segs_per_sec));
	range.len = BYTES_PER_SEC(sbi);
	range.minlen = bdev_discard_granularity(sbi->sb->s_bdev);
	ret = f2fs_trim_fs_wait(sbi, &range);
	if (unlikely(ret < 0)) {
		f2fs_err(sbi, "%s(%d) trim range: start: %llu, len: %llu, ret: %d",
				__func__, __LINE__, range.start, range.len, ret);

		spin_lock(&free_i->segmap_lock);

		for (i = 0; i < SEGS_PER_SEC(sbi); i++) {
			segno = GET_SEG_FROM_SEC(sbi, secno) + i;
			__set_free_locked(sbi, segno);
			vlu_debug(sbi, "release segno: %u", segno);
		}
		clear_bit(secno, vlu_info->vlu_secmap);
		vlu_info->vlu_last_secno = secno + 1;
		vlu_info->vlu_sections--;
		vlu_info->vlu_bytes -= BYTES_PER_SEC(sbi);
		vlu_reserve_bytes += BYTES_PER_SEC(sbi);
		spin_unlock(&free_i->segmap_lock);

		spin_lock(&sbi->stat_lock);
		sbi->sec_vlu_reserved_blocks -= BLKS_PER_SEC(sbi);
		sbi->current_reserved_blocks -= BLKS_PER_SEC(sbi);
		spin_unlock(&sbi->stat_lock);
	}

	vlu_debug(sbi, "trim range: start: %llu, len: %llu, ret: %d",
			range.start, range.len, ret);

	if (vlu_reserve_bytes > 0) {
		vlu_debug(sbi, "vlu_reserve_bytes: %llu", vlu_reserve_bytes);
		goto next_alloc;
	}

vlu_unlock:
	mutex_unlock(&vlu_mutex);
	if (!ret)
		f2fs_update_time(sbi, REQ_TIME);
	else
		f2fs_sec_vlu_release(filp, request_bytes - vlu_reserve_bytes);

	return ret;
}

int f2fs_sec_vlu_release(struct file *filp, u64 vlu_release_bytes)
{
	struct inode *inode = file_inode(filp);
	struct f2fs_sb_info *sbi = F2FS_I_SB(inode);
	struct free_segmap_info *free_i = FREE_I(sbi);
	struct f2fs_vlu_info *vlu_info;
	unsigned int  secno = 0, segno;
	int ret, i;
	block_t vlu_released_blocks = 0;

	mutex_lock(&vlu_mutex);
	vlu_info = sbi->vlu_info;
	if (!vlu_info) {
		ret = -EINVAL;
		goto vlu_unlock;
	}

	spin_lock(&free_i->segmap_lock);

	ret = f2fs_sec_vlu_capacity_check(inode, vlu_release_bytes, false /* is_reserve */);
	if (ret) {
		spin_unlock(&free_i->segmap_lock);
		goto vlu_unlock;
	}

	while (vlu_release_bytes) {
		secno = find_next_bit(vlu_info->vlu_secmap, MAIN_SECS(sbi), secno);
		if (secno >= MAIN_SECS(sbi)) {
			spin_unlock(&free_i->segmap_lock);
			f2fs_err(sbi, "%s(%d) origin vlu_bytes: %llu, vlu_release_bytes: %llu, vlu_sections: %u",
					__func__, __LINE__, vlu_info->vlu_bytes,
					vlu_release_bytes, vlu_info->vlu_sections);
			ret = -EFSCORRUPTED;
			goto vlu_unlock;
		}

		vlu_debug(sbi, "release secno: %u", secno);
		for (i = 0; i < SEGS_PER_SEC(sbi); i++) {
			segno = GET_SEG_FROM_SEC(sbi, secno) + i;
			__set_free_locked(sbi, segno);
			vlu_debug(sbi, "release segno: %u", segno);
		}
		clear_bit(secno, vlu_info->vlu_secmap);
		vlu_info->vlu_sections--;
		vlu_info->vlu_bytes -= BYTES_PER_SEC(sbi);
		vlu_released_blocks += BLKS_PER_SEC(sbi);
		vlu_release_bytes -= BYTES_PER_SEC(sbi);
	}
	spin_unlock(&free_i->segmap_lock);

#ifdef CONFIG_F2FS_FS_VLU_USER_TEST
	if (bitmap_weight(vlu_info->vlu_secmap, MAIN_SECS(sbi)) != vlu_info->vlu_sections) {
		f2fs_err(sbi, "VLU release: section count mismatch after update");
		BUG();
	}
#endif

	spin_lock(&sbi->stat_lock);
	sbi->sec_vlu_reserved_blocks -= vlu_released_blocks;
	sbi->current_reserved_blocks -= vlu_released_blocks;
	spin_unlock(&sbi->stat_lock);

vlu_unlock:
	mutex_unlock(&vlu_mutex);
	if (!ret)
		f2fs_update_time(sbi, REQ_TIME);

	return ret;
}

unsigned int f2fs_sec_vlu_get_sections(struct f2fs_sb_info *sbi)
{
	unsigned int ret = 0;

	mutex_lock(&vlu_mutex);

	if (!sbi->vlu_info)
		goto vlu_unlock;

	ret = sbi->vlu_info->vlu_sections;
vlu_unlock:
	mutex_unlock(&vlu_mutex);

	return ret;
}

unsigned long long f2fs_sec_vlu_get_bytes(struct f2fs_sb_info *sbi)
{
	unsigned long long ret = 0;

	mutex_lock(&vlu_mutex);

	if (!sbi->vlu_info)
		goto vlu_unlock;

	ret = sbi->vlu_info->vlu_bytes;
vlu_unlock:
	mutex_unlock(&vlu_mutex);

	return ret;
}
