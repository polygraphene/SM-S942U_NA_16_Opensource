// SPDX-License-Identifier: GPL-2.0
/*
 * fs/f2fs/lfo.c
 *
 * Copyright (c) 2025 Samsung Electronics Co., Ltd.
 *             http://www.samsung.com/
 */

#include <linux/fs.h>
#include <linux/f2fs_fs.h>
#include <uapi/linux/f2fs.h>

#include "f2fs.h"
#include "segment.h"
#include "node.h"
#include "xattr.h"

static struct kmem_cache *lfo_i_info_slab;

static inline struct lfo_inode_info *LFO_II(struct inode *inode)
{
	return (struct lfo_inode_info *)(F2FS_I(inode)->i_lfo_info);
}

/* lfo_info lock should be held */
bool f2fs_is_lfo_blkaddr(struct f2fs_sb_info *sbi, block_t blkaddr)
{
	struct f2fs_lfo_info *lfo_info = LFO_I(sbi);

	if (blkaddr >= lfo_info->start_blkaddr &&
			blkaddr < lfo_info->end_blkaddr)
		return true;

	return false;
}

bool f2fs_is_lfo_seg(struct f2fs_sb_info *sbi, unsigned int segno)
{
	return f2fs_is_lfo_blkaddr(sbi, START_BLOCK(sbi, segno));
}

bool f2fs_is_lfo_sec(struct f2fs_sb_info *sbi, unsigned int secno)
{
	return f2fs_is_lfo_seg(sbi, GET_SEG_FROM_SEC(sbi, secno));
}

static bool has_enough_free_secs_for_lfo(struct f2fs_sb_info *sbi,
						unsigned int secs)
{
	struct f2fs_lfo_info *lfo_info = LFO_I(sbi);

	if (lfo_info->nr_free_secs >= secs)
		return true;
	else
		return false;
}

static int f2fs_get_lfo_context(struct inode *inode,
			struct f2fs_lfo_context *lfo_ctx)
{
	return f2fs_getxattr(inode, F2FS_XATTR_INDEX_TRUSTED,
			F2FS_XATTR_NAME_LFO, lfo_ctx,
			sizeof(struct f2fs_lfo_context), NULL);
}

static int f2fs_set_lfo_context(struct inode *inode,
			struct f2fs_lfo_context *lfo_ctx, int flags)
{
	return f2fs_setxattr(inode, F2FS_XATTR_INDEX_TRUSTED,
			F2FS_XATTR_NAME_LFO, lfo_ctx,
			sizeof(struct f2fs_lfo_context), NULL, flags);
}

static int f2fs_update_lfo_context(struct inode *inode)
{
	struct lfo_inode_info *i_lfo = LFO_II(inode);
	struct f2fs_lfo_context lfo_ctx;

	lfo_ctx.version = cpu_to_le32(i_lfo->version);
	lfo_ctx.flags = cpu_to_le32(i_lfo->flags);
	lfo_ctx.level = cpu_to_le32(i_lfo->level);
	lfo_ctx.mig_count = cpu_to_le32(i_lfo->mig_count);

	return f2fs_set_lfo_context(inode, &lfo_ctx, XATTR_REPLACE);
}

struct lfo_inode_info *f2fs_get_lfo_info(struct inode *inode)
{
	struct lfo_inode_info *i_lfo = LFO_II(inode);
	struct f2fs_lfo_context lfo_ctx;
	int ret;

	if (i_lfo)
		return i_lfo;

	ret = f2fs_get_lfo_context(inode, &lfo_ctx);
	if (ret < 0)
		return ERR_PTR(ret);

	i_lfo = f2fs_kmem_cache_alloc(lfo_i_info_slab,
			GFP_KERNEL, true, NULL);
	if (!i_lfo)
		return ERR_PTR(-ENOMEM);

	i_lfo->version = le32_to_cpu(lfo_ctx.version);
	i_lfo->flags = le32_to_cpu(lfo_ctx.flags);
	i_lfo->level = le32_to_cpu(lfo_ctx.level);
	i_lfo->mig_count = le32_to_cpu(lfo_ctx.mig_count);
	i_lfo->m_flags = 0;

	F2FS_I(inode)->i_lfo_info = i_lfo;

	return i_lfo;
}

void f2fs_remove_lfo_info(struct inode *inode)
{
	struct lfo_inode_info *i_lfo = LFO_II(inode);

	if (i_lfo) {
		F2FS_I(inode)->i_lfo_info = NULL;
		kmem_cache_free(lfo_i_info_slab, i_lfo);
	}
}

int f2fs_lfo_running_defrag(struct inode *inode)
{
	struct lfo_inode_info *i_lfo = LFO_II(inode);

	if (!f2fs_is_lfo_inode(inode))
		return 0;

	return (i_lfo->m_flags & LFOI_FLAG_DEFRAGMENTING);
}

bool f2fs_is_lfo_inode(struct inode *inode)
{
	struct lfo_inode_info *i_lfo = LFO_II(inode);

	if (!i_lfo)
		return false;

	if (i_lfo->level > LFO_LEVEL_NONE &&
		i_lfo->level < LFO_LEVEL_MAX)
		return true;

	return false;
}

bool f2fs_is_cont_inode(struct inode *inode)
{
	struct lfo_inode_info *i_lfo = LFO_II(inode);

	if (f2fs_is_lfo_inode(inode) &&
			(i_lfo->flags & F2FS_LFO_CONCRETE_FL))
		return true;

	return false;
}

int f2fs_set_lfo_inode(struct inode *inode, u32 level,
		struct lfo_inode_info *i_lfo)
{
	struct f2fs_lfo_context lfo_ctx = {
		.version = cpu_to_le32(0),
		.flags = cpu_to_le32(0),
		.level = cpu_to_le32(level),
		.mig_count = cpu_to_le32(0),
	};
	int err;

	if (i_lfo) {
		unsigned int old_level = i_lfo->level;
		unsigned int old_flags = i_lfo->flags;
		unsigned int old_mig_count = i_lfo->mig_count;

		if (i_lfo->level == level)
			return 0;

		if (i_lfo->mig_count > LFO_MIG_THRESHOLD)
			return -EINVAL;

		i_lfo->level = level;
		if (level == LFO_LEVEL_NONE) {
			i_lfo->flags = 0;
			i_lfo->mig_count = 0;
		}

		err = f2fs_update_lfo_context(inode);
		if (err) {
			i_lfo->level = old_level;
			i_lfo->flags = old_flags;
			i_lfo->mig_count = old_mig_count;
		}

		return err;
	}

	i_lfo = f2fs_kmem_cache_alloc(lfo_i_info_slab,
			GFP_KERNEL, false, NULL);
	if (!i_lfo)
		return -ENOMEM;

	err = f2fs_set_lfo_context(inode, &lfo_ctx, XATTR_CREATE);
	if (err) {
		kmem_cache_free(lfo_i_info_slab, i_lfo);
		return err;
	}

	i_lfo->version = 0;
	i_lfo->flags = 0;
	i_lfo->level = level;
	i_lfo->mig_count = 0;
	F2FS_I(inode)->i_lfo_info = i_lfo;

	return 0;
}

int f2fs_clear_lfo_inode(struct inode *inode)
{
	struct lfo_inode_info *i_lfo;

	i_lfo = f2fs_get_lfo_info(inode);
	if (IS_ERR(i_lfo)) {
		if (PTR_ERR(i_lfo) == -ENODATA)
			return 0;
		return PTR_ERR(i_lfo);
	}

	if (!(i_lfo->flags & F2FS_LFO_CONCRETE_FL))
		return 0;

	i_lfo->flags = 0;
	i_lfo->mig_count++;

	return f2fs_update_lfo_context(inode);
}

static void reset_curseg_fields_lfo(struct f2fs_sb_info *sbi)
{
	struct curseg_info *curseg = CURSEG_I(sbi, CURSEG_COLD_DATA_LFO);

	mutex_lock(&curseg->curseg_mutex);
	if (curseg->segno == NULL_SEGNO) {
		mutex_unlock(&curseg->curseg_mutex);
		return;
	}

	if (get_valid_blocks(sbi, curseg->segno, false))
		write_sum_page_ext(sbi, curseg->sum_blk,
				GET_SUM_BLOCK(sbi, curseg->segno));

	curseg->inited = false;
	curseg->segno = NULL_SEGNO;
	curseg->next_segno = 0;
	mutex_unlock(&curseg->curseg_mutex);
}

static void set_curseg_lfo(struct f2fs_sb_info *sbi, unsigned int segno)
{
	struct sit_info *sit_i = SIT_I(sbi);
	struct curseg_info *curseg = CURSEG_I(sbi, CURSEG_COLD_DATA_LFO);

	f2fs_down_read(&SM_I(sbi)->curseg_lock);
	mutex_lock(&curseg->curseg_mutex);
	down_write(&sit_i->sentry_lock);

	curseg->next_segno = segno;
	reset_curseg_ext(sbi, CURSEG_COLD_DATA_LFO, 1);
	curseg->alloc_type = LFS;

	up_write(&sit_i->sentry_lock);
	mutex_unlock(&curseg->curseg_mutex);
	f2fs_up_read(&SM_I(sbi)->curseg_lock);
}

void new_curseg_lfo(struct f2fs_sb_info *sbi, struct curseg_info *curseg)
{
	unsigned int segno = curseg->segno;

	if (curseg->inited)
		write_sum_page_ext(sbi, curseg->sum_blk, GET_SUM_BLOCK(sbi, segno));

	curseg->next_segno = segno + 1;
	reset_curseg_ext(sbi, CURSEG_COLD_DATA_LFO, 1);
	curseg->alloc_type = LFS;
}

void f2fs_update_lfo_sec_info(struct f2fs_sb_info *sbi,
		unsigned int secno, bool free)
{
	struct f2fs_lfo_info *lfo_info = LFO_I(sbi);

	if (!f2fs_is_lfo_sec(sbi, secno))
		return;

	if (free)
		lfo_info->nr_free_secs += 1;
	else
		lfo_info->nr_free_secs -= 1;
}

int f2fs_gc_lfo_control(struct inode *inode)
{
	struct lfo_inode_info *i_lfo = LFO_II(inode);

	if (!f2fs_is_cont_inode(inode))
		return 0;

	i_lfo->flags = 0;

	return f2fs_update_lfo_context(inode);
}

bool f2fs_lfo_should_update_inplace(struct inode *inode,
		struct f2fs_io_info *fio)
{
	struct f2fs_sb_info *sbi = F2FS_I_SB(inode);

	if (!f2fs_lfo_enabled(sbi))
		return false;

	if (!f2fs_is_cont_inode(inode))
		return false;

	if (fio && page_private_gcing(fio->page)) {
		struct lfo_inode_info *i_lfo = LFO_II(inode);

		i_lfo->flags &= ~F2FS_LFO_CONCRETE_FL;
		return false;
	}

	return true;
}

/*
 * This function only determines whether the data in the section is movable or not.
 * In cases such as the current segment or get page error,
 * it is considered movable at this point, as it may become movable upon retry.
 */
static bool is_movable_sec(struct f2fs_sb_info *sbi, unsigned int secno)
{
	struct sit_info *sit_i = SIT_I(sbi);
	struct f2fs_summary_block *sum_node;
	struct f2fs_summary sum;
	struct inode *inode;
	struct page *page;
	unsigned int segno = GET_SEG_FROM_SEC(sbi, secno);
	unsigned int usable_blks_in_seg;
	int off;
	nid_t ino, nid;

	down_write(&sit_i->sentry_lock);
	if (sec_usage_check(sbi, secno)) {
		up_write(&sit_i->sentry_lock);
		return true;
	}

	if (get_valid_blocks(sbi, segno, true) != CAP_BLKS_PER_SEC(sbi)) {
		up_write(&sit_i->sentry_lock);
		return true;
	}
	up_write(&sit_i->sentry_lock);

	/*
	 * determines the pinning section by reading only one block
	 * because the reliable pinning ensures that all data
	 * in a section is either pinned or not pinned.
	 */
	page = f2fs_get_sum_page(sbi, segno);
	if (IS_ERR(page))
		return true;
	unlock_page(page);

	sum_node = (struct f2fs_summary_block *)page_address(page);
	if (GET_SUM_TYPE(&(sum_node->footer)) == SUM_TYPE_NODE) {
		f2fs_put_page(page, 0);
		return true;
	}

	usable_blks_in_seg = f2fs_usable_blks_in_seg(sbi, segno);
	for (off = 0; off < usable_blks_in_seg; off++) {
		if (check_valid_map_ext(sbi, segno, off) != 0)
			break;
	}

	/* there is no valid block */
	if (off == usable_blks_in_seg) {
		f2fs_put_page(page, 0);
		return true;
	}

	sum = sum_node->entries[off];
	nid = le32_to_cpu(sum.nid);
	f2fs_put_page(page, 0);

	page = f2fs_get_node_page(sbi, nid);
	if (IS_ERR(page))
		return true;

	ino = ino_of_node(page);
	f2fs_put_page(page, 1);

	inode = f2fs_iget(sbi->sb, ino);
	if (IS_ERR(inode))
		return true;

	if (f2fs_is_pinned_file(inode)) {
		iput(inode);
		return false;
	}

	if (f2fs_is_cont_inode(inode)) {
		iput(inode);
		return false;
	}

	iput(inode);
	return true;
}

static unsigned int get_best_lfo_position(struct f2fs_sb_info *sbi,
		unsigned int nr_sec, int level)
{
	struct f2fs_lfo_info *lfo_info = LFO_I(sbi);
	unsigned int secno, end_secno;
	unsigned int target_sec = NULL_SECNO;
	unsigned int len = 0;

	if (nr_sec > lfo_info->nr_secs)
		return NULL_SECNO;

	spin_lock(&lfo_info->lock);
	secno = GET_SECNO(sbi, lfo_info->start_blkaddr);
	end_secno = GET_SECNO(sbi, lfo_info->end_blkaddr);
	spin_unlock(&lfo_info->lock);

	f2fs_down_write(&sbi->gc_lock);
	for (; secno < end_secno; secno++) {
		if (is_movable_sec(sbi, secno)) {
			if (target_sec == NULL_SECNO)
				target_sec = secno;
			len++;
		} else {
			target_sec = NULL_SECNO;
			len = 0;
		}

		if (len == nr_sec) {
			f2fs_up_write(&sbi->gc_lock);
			return target_sec;
		}

		if ((len + (end_secno - secno - 1)) < nr_sec)
			break;
	}
	f2fs_up_write(&sbi->gc_lock);

	return NULL_SECNO;
}

static int allocate_lfo_section(struct f2fs_sb_info *sbi, unsigned int secno)
{
	struct free_segmap_info *free_i = FREE_I(sbi);
	struct f2fs_lfo_info *lfo_info = LFO_I(sbi);
	unsigned int segno = GET_SEG_FROM_SEC(sbi, secno);
	int i, j, ret = 0;

	f2fs_lock_op(sbi);
	spin_lock(&lfo_info->lock);
	spin_lock(&free_i->segmap_lock);

	for (i = 0; i < SEGS_PER_SEC(sbi); i++) {
		if (test_bit(segno + i, free_i->free_segmap)) {
			for (j = 0; j < i; j++)
				__set_free_locked(sbi, segno + j);
			ret = -EAGAIN;
			goto out;
		}
		__set_inuse(sbi, segno + i);
	}

out:
	spin_unlock(&free_i->segmap_lock);
	spin_unlock(&lfo_info->lock);
	f2fs_unlock_op(sbi);

	return ret;
}

static int alloc_lfo_secs(struct f2fs_sb_info *sbi, unsigned int *ofs,
				unsigned int *req_len, int level)
{
	struct f2fs_lfo_info *lfo_info = LFO_I(sbi);
	struct free_segmap_info *free_i = FREE_I(sbi);
	unsigned int secno, end, end_secno, segno, len;
	int i, ret = 0;

	if (level <= LFO_LEVEL_NONE || level >= LFO_LEVEL_MAX)
		return -EINVAL;

	if (*req_len > lfo_info->nr_free_secs)
		return -ENOSPC;

	f2fs_lock_op(sbi);
	spin_lock(&lfo_info->lock);
	secno = GET_SECNO(sbi, lfo_info->start_blkaddr);
	end_secno = GET_SECNO(sbi, lfo_info->end_blkaddr);

	spin_lock(&free_i->segmap_lock);
	while (secno < end_secno) {
		secno = find_next_zero_bit(free_i->free_secmap, end_secno, secno);
		end = find_next_bit(free_i->free_secmap, end_secno, secno);
		len = end - secno;

		if (len >= *req_len)
			break;

		secno = end;
	}

	if (secno >= end_secno) {
		ret = -ENOSPC;
		goto out_unlock;
	}

	*ofs = secno;
	segno = GET_SEG_FROM_SEC(sbi, *ofs);
	for (i = 0; i < (*req_len * SEGS_PER_SEC(sbi)); i++)
		__set_inuse(sbi, segno + i);

out_unlock:
	spin_unlock(&free_i->segmap_lock);
	spin_unlock(&lfo_info->lock);
	f2fs_unlock_op(sbi);

	return ret;
}

#define LFO_DEFRAG_TIMEOUT 60
static bool lfo_defrag_time_over(struct f2fs_lfo_info *lfo_info,
		unsigned long start)
{
	spin_lock(&lfo_info->lock);
	if (lfo_info->abort) {
		spin_unlock(&lfo_info->lock);
		return true;
	}
	spin_unlock(&lfo_info->lock);

	return time_after(jiffies, start + LFO_DEFRAG_TIMEOUT * HZ);
}

static bool check_lfo_map(struct f2fs_sb_info *sbi, struct f2fs_map_blocks *map)
{
	struct f2fs_lfo_info *lfo_info = LFO_I(sbi);
	unsigned int blks_per_sec = BLKS_PER_SEC(sbi);
	block_t sec_blks = CAP_BLKS_PER_SEC(sbi);

	if (!(map->m_flags & F2FS_MAP_FLAGS))
		return false;

	if ((map->m_pblk - SM_I(sbi)->main_blkaddr) % blks_per_sec)
		return false;

	if (map->m_len % sec_blks)
		return false;

	spin_lock(&lfo_info->lock);
	if (!f2fs_is_lfo_blkaddr(sbi, map->m_pblk) ||
		!f2fs_is_lfo_blkaddr(sbi, map->m_pblk + map->m_len - 1)) {
		spin_unlock(&lfo_info->lock);
		return false;
	}
	spin_unlock(&lfo_info->lock);

	return true;
}

static int is_contiguous_blkaddrs(struct inode *inode,
		pgoff_t pg_start, pgoff_t pg_end)
{
	struct f2fs_map_blocks map = {
		.m_next_extent = NULL,
		.m_seg_type = NO_CHECK_TYPE,
		.m_may_create = false,
	};
	pgoff_t next_pgofs;
	block_t blk_end = 0;
	int err;

	map.m_lblk = pg_start;
	map.m_next_pgofs = &next_pgofs;

	while (map.m_lblk < pg_end) {
		map.m_len = pg_end - map.m_lblk;
		err = f2fs_map_blocks(inode, &map, F2FS_GET_BLOCK_DEFAULT);
		if (err)
			return err;

		if (!(map.m_flags & F2FS_MAP_FLAGS))
			return 0;

		if (blk_end && blk_end != map.m_pblk)
			return 0;

		blk_end = map.m_pblk + map.m_len;
		map.m_lblk += map.m_len;
	}

	return 1;
}

static int unsparse_blocks(struct inode *inode,
		pgoff_t pg_start, pgoff_t pg_end)
{
	struct f2fs_map_blocks map = {
		.m_next_extent = NULL,
		.m_seg_type = NO_CHECK_TYPE,
		.m_may_create = false,
	};
	pgoff_t next_pgofs;
	int err = 0;

	map.m_lblk = pg_start;
	map.m_next_pgofs = &next_pgofs;

	while (map.m_lblk < pg_end) {
		map.m_len = pg_end - map.m_lblk;
		err = f2fs_map_blocks(inode, &map, F2FS_GET_BLOCK_DEFAULT);
		if (err)
			return err;

		if (!(map.m_flags & F2FS_MAP_FLAGS)) {
			for (; map.m_lblk < next_pgofs &&
					map.m_lblk < pg_end; map.m_lblk++) {
				err = fill_zero_ext(inode, map.m_lblk,
						0, F2FS_BLKSIZE);
				if (err)
					return err;
			}

			continue;
		}

		map.m_lblk += map.m_len;
	}

	return err;
}

static bool is_contiguous_extent_cache_for_lfo(struct inode *inode,
		struct lfo_inode_info *i_lfo, pgoff_t start, pgoff_t end)
{
	struct f2fs_sb_info *sbi = F2FS_I_SB(inode);
	struct extent_info ei = {};

	while (start < end) {
		if (f2fs_lookup_read_extent_cache(inode, start, &ei)) {
			if (ei.fofs + ei.len >= end)
				return true;
			if (i_lfo->level == LFO_LEVEL_HIGH)
				return false;
			if (!IS_ALIGNED(ei.fofs + ei.len, BLKS_PER_SEG(sbi)))
				return false;

			start += ei.len;
		} else {
			return false;
		}
	}
	return true;
}

static void lfo_drop_largest_extent(struct inode *inode)
{
	struct extent_tree *et = F2FS_I(inode)->extent_tree[EX_READ];
	pgoff_t total_blks = DIV_ROUND_UP(i_size_read(inode), PAGE_SIZE);
	bool updated = false;

	if (!et)
		return;

	write_lock(&et->lock);
	if (et->largest.len < total_blks) {
		et->largest.len = 0;
		updated = true;
	}
	write_unlock(&et->lock);

	if (updated)
		f2fs_mark_inode_dirty_sync(inode, true);
}

// Copied from f2fs_defragment_range()
int f2fs_lfo_defragment(struct f2fs_sb_info *sbi, struct file *filp,
			pgoff_t pg_start, pgoff_t pg_end, unsigned int *len)
{
	struct sit_info *sit_i = SIT_I(sbi);
	struct inode *inode = file_inode(filp);
	struct f2fs_lfo_info *lfo_info = LFO_I(sbi);
	struct lfo_inode_info *i_lfo = LFO_II(inode);
	struct f2fs_map_blocks map = { .m_next_pgofs = NULL,
					.m_next_extent = NULL,
					.m_seg_type = NO_CHECK_TYPE,
					.m_may_create = false };
	pgoff_t pg_ofs, pg_len;
	unsigned int total_blks = 0, sec_num, dst_sec;
	unsigned int blkofs;
	block_t sec_blks, blk_end = 0;
	int err;
	unsigned long start_time, now;
	unsigned int last_remain;
	bool last_sec = false;

	/* LFO defragment allows only from 0 to the end of the file */
	if (pg_start != 0 ||
		pg_end != DIV_ROUND_UP(i_size_read(inode), PAGE_SIZE))
		return -EINVAL;

	if (unlikely(f2fs_cp_error(sbi)))
		return -EIO;

	if (is_sbi_flag_set(sbi, SBI_CP_DISABLED))
		return -EINVAL;

	if (f2fs_lfs_mode(sbi))
		return -EINVAL;

	if (is_sbi_flag_set(sbi, SBI_NEED_FSCK))
		return -EFSCORRUPTED;

	start_time = now = jiffies;
	if (i_lfo->flags & F2FS_LFO_CONCRETE_FL) {
		err = 0;
		goto out;
	}

	/* writeback all dirty pages in the range */
	err = filemap_write_and_wait_range(inode->i_mapping, 0, LLONG_MAX);
	if (err)
		goto out;

	if (f2fs_has_compressed_data(inode)) {
		err = -EINVAL;
		goto out;
	}

	if (lfo_defrag_time_over(lfo_info, start_time)) {
		err = -EAGAIN;
		goto out;
	}

	pg_ofs = pg_start;
	sec_blks = CAP_BLKS_PER_SEC(sbi);

	down_write(&lfo_info->curseg_rwsem);

	/*
	 * lookup mapping info in extent cache, skip defragmenting if physical
	 * block addresses are continuous.
	 */
	if (is_contiguous_extent_cache_for_lfo(inode, i_lfo, pg_start, pg_end)) {
		*len = 0;
		up_write(&lfo_info->curseg_rwsem);

		if (i_lfo->flags & F2FS_LFO_DEFRAGMENT_FL) {
			i_lfo->flags &= ~F2FS_LFO_DEFRAGMENT_FL;
			f2fs_update_lfo_context(inode);
		}
		goto skip_out;
	}

	err = is_contiguous_blkaddrs(inode, pg_start, pg_end);
	if (err < 0)
		goto out_unlock;

	if (err == 1) {
		err = 0;
		*len = 0;
		up_write(&lfo_info->curseg_rwsem);

		if (i_lfo->flags & F2FS_LFO_DEFRAGMENT_FL) {
			i_lfo->flags &= ~F2FS_LFO_DEFRAGMENT_FL;
			f2fs_update_lfo_context(inode);
		}
		goto skip_out;
	}

	/*
	 * If defragmentation is in progress, the first contiguous extents
	 * are used as a reference point to attempt defragmentation.
	 */
	map.m_lblk = pg_start;
	while (i_lfo->flags & F2FS_LFO_DEFRAGMENT_FL && map.m_lblk < pg_end) {
		map.m_len = pg_end - map.m_lblk;
		err = f2fs_map_blocks(inode, &map, F2FS_GET_BLOCK_DEFAULT);
		if (err)
			goto out_unlock;

		/* When block map does not match with LFO, ignore defrag flag. */
		if (!blk_end && !check_lfo_map(sbi, &map)) {
			i_lfo->flags &= ~F2FS_LFO_DEFRAGMENT_FL;
		} else if (blk_end && (!check_lfo_map(sbi, &map) ||
					blk_end != map.m_pblk)) {
			unsigned int i, nr_secs;

			dst_sec = GET_SECNO(sbi, blk_end);
			nr_secs = DIV_ROUND_UP(pg_end - map.m_lblk, sec_blks);

			f2fs_down_write(&sbi->gc_lock);
			for (i = 0; i < nr_secs; i++) {
				if (!is_movable_sec(sbi, dst_sec + i))
					break;
			}
			f2fs_up_write(&sbi->gc_lock);

			if (i == nr_secs) {
				pg_ofs = map.m_lblk;
				goto get_sec;
			}

			i_lfo->flags &= ~F2FS_LFO_DEFRAGMENT_FL;
		}

		blk_end = map.m_pblk + map.m_len;
		map.m_lblk += map.m_len;
	}

	if (has_not_enough_free_secs(sbi, 0,
			reserved_segments(sbi) * SEGS_PER_SEC(sbi) * 2)) {
		err = -ENOSPC;
		goto out_unlock;
	}

	sec_num = DIV_ROUND_UP(pg_end, sec_blks);
	dst_sec = get_best_lfo_position(sbi, sec_num, i_lfo->level);

	if (dst_sec == NULL_SECNO) {
		err = -ENOSPC;
		goto out_unlock;
	}

	if (lfo_defrag_time_over(lfo_info, start_time)) {
		err = -EAGAIN;
		goto out_unlock;
	}

get_sec:
	err = unsparse_blocks(inode, pg_ofs, pg_end);
	if (err)
		goto out_unlock;

	/* writeback all dirty pages in the range */
	err = filemap_write_and_wait_range(inode->i_mapping, 0, LLONG_MAX);
	if (err)
		goto out_unlock;

	if (lfo_defrag_time_over(lfo_info, start_time)) {
		err = -EAGAIN;
		goto out_unlock;
	}

	pg_len = pg_end - pg_ofs;

	filemap_invalidate_lock(inode->i_mapping);
	set_inode_flag(inode, FI_ALIGNED_WRITE);
	set_inode_flag(inode, FI_OPU_WRITE);
	i_lfo->m_flags |= LFOI_FLAG_DEFRAGMENTING;

	while (pg_len > 0) {
		struct cp_control cpc = { CP_RESIZE, 0, 0, 0 };
		block_t nr_block = min(sec_blks, pg_len);

		if (pg_len < sec_blks) {
			last_sec = true;
			last_remain = sec_blks - pg_len;
		}

		// gc one section
		f2fs_down_write(&sbi->gc_lock);
		f2fs_down_write(&sbi->cp_global_sem);

		down_write(&sit_i->sentry_lock);
		if (sec_usage_check(sbi, dst_sec)) {
			up_write(&sit_i->sentry_lock);
			f2fs_up_write(&sbi->cp_global_sem);
			f2fs_up_write(&sbi->gc_lock);
			err = -EBUSY;
			break;
		}
		up_write(&sit_i->sentry_lock);

		err = f2fs_gc_range(sbi, dst_sec, dst_sec, false, 0);
		if (err) {
			f2fs_up_write(&sbi->cp_global_sem);
			f2fs_up_write(&sbi->gc_lock);
			break;
		}

		stat_inc_cp_call_count(sbi, TOTAL_CALL);
		err = f2fs_write_checkpoint(sbi, &cpc);
		f2fs_up_write(&sbi->cp_global_sem);
		f2fs_up_write(&sbi->gc_lock);
		if (err)
			break;

		err = allocate_lfo_section(sbi, dst_sec);
		if (err)
			break;

		set_curseg_lfo(sbi, GET_SEG_FROM_SEC(sbi, dst_sec));

		blkofs = 0;
		f2fs_down_write(&F2FS_I(inode)->i_gc_rwsem[WRITE]);
do_map:
		map.m_lblk = pg_ofs;
		map.m_len = pg_end - pg_ofs;
		err = f2fs_map_blocks(inode, &map, F2FS_GET_BLOCK_DEFAULT);
		if (err) {
			f2fs_up_write(&F2FS_I(inode)->i_gc_rwsem[WRITE]);
			goto clear_out;
		}

		if (!(map.m_flags & F2FS_MAP_FLAGS)) {
			/*
			 * If such a case is found in the commercialized code,
			 * return EAGAIN to allow retrying the defragmentation
			 */
			f2fs_up_write(&F2FS_I(inode)->i_gc_rwsem[WRITE]);
			err = -EAGAIN;
			goto clear_out;
		}

		set_inode_flag(inode, FI_SKIP_WRITES);

		while (blkofs < nr_block) {
			struct page *page;

			page = f2fs_get_lock_data_page(inode, pg_ofs, true);
			if (IS_ERR(page)) {
				f2fs_up_write(&F2FS_I(inode)->i_gc_rwsem[WRITE]);
				err = PTR_ERR(page);
				goto clear_out;
			}

			set_page_dirty(page);
			f2fs_put_page(page, 1);

			pg_ofs++;
			blkofs++;
			pg_len--;
			total_blks++;

			if (pg_ofs >= map.m_lblk + map.m_len)
				goto do_map;
		}

		clear_inode_flag(inode, FI_SKIP_WRITES);

		err = filemap_fdatawrite(inode->i_mapping);
		if (err) {
			f2fs_up_write(&F2FS_I(inode)->i_gc_rwsem[WRITE]);
			break;
		}

		if (last_sec) {
			err = f2fs_truncate_blocks(inode, pg_ofs << PAGE_SHIFT, true);
			if (err) {
				f2fs_up_write(&F2FS_I(inode)->i_gc_rwsem[WRITE]);
				goto clear_out;
			}

			memset(&map, 0, sizeof(map));
			map.m_lblk = pg_ofs;
			map.m_len = last_remain;
			map.m_seg_type = CURSEG_COLD_DATA_LFO;
			map.m_may_create = true;

			err = f2fs_map_blocks(inode, &map, F2FS_GET_BLOCK_PRE_DIO);
			file_dont_truncate(inode);
			if (err) {
				f2fs_up_write(&F2FS_I(inode)->i_gc_rwsem[WRITE]);
				goto clear_out;
			}

			total_blks += map.m_len;
		}

		f2fs_up_write(&F2FS_I(inode)->i_gc_rwsem[WRITE]);
		i_lfo->flags |= F2FS_LFO_DEFRAGMENT_FL;
		dst_sec++;
		now = jiffies;

		if (lfo_defrag_time_over(lfo_info, start_time) && pg_len > 0) {
			err = -EAGAIN;
			goto clear_out;
		}
	}

clear_out:
	reset_curseg_fields_lfo(sbi);

	i_lfo->m_flags &= ~LFOI_FLAG_DEFRAGMENTING;
	clear_inode_flag(inode, FI_SKIP_WRITES);
	clear_inode_flag(inode, FI_OPU_WRITE);
	clear_inode_flag(inode, FI_ALIGNED_WRITE);
	filemap_invalidate_unlock(inode->i_mapping);
out_unlock:
	up_write(&lfo_info->curseg_rwsem);
out:
	if (!err || err == -EAGAIN || err == -EBUSY) {
		if (!err) {
			i_lfo->flags &= ~F2FS_LFO_DEFRAGMENT_FL;
			i_lfo->flags |= F2FS_LFO_CONCRETE_FL;
		}
		*len = total_blks;
		lfo_drop_largest_extent(inode);
		f2fs_precache_extents(inode);
		f2fs_update_lfo_context(inode);
	} else {
		f2fs_clear_lfo_inode(inode);
	}

	spin_lock(&lfo_info->lock);
	if (lfo_info->abort)
		lfo_info->abort = 0;
	spin_unlock(&lfo_info->lock);

skip_out:
	return err;
}

int f2fs_expand_lfo_file(struct inode *inode, loff_t offset, loff_t len)
{
	struct f2fs_sb_info *sbi = F2FS_I_SB(inode);
	struct f2fs_lfo_info *lfo_info = LFO_I(sbi);
	struct f2fs_map_blocks map = {
		.m_next_extent = NULL,
		.m_seg_type = NO_CHECK_TYPE,
		.m_may_create = true
	};
	struct lfo_inode_info *i_lfo;
	struct lfo_sec_extent tmp = { .len = 0,	};
	pgoff_t pg_len;
	loff_t new_size;
	block_t sec_blks, expanded = 0;
	unsigned int nr_secs, secno, segno;
	int i, err;

	if (!lfo_info->enable_alloc)
		return -EOPNOTSUPP;

	if (is_sbi_flag_set(sbi, SBI_CP_DISABLED))
		return -EINVAL;

	if (f2fs_lfs_mode(sbi))
		return -EINVAL;

	if (is_sbi_flag_set(sbi, SBI_NEED_FSCK))
		return -EFSCORRUPTED;

	if (F2FS_HAS_BLOCKS(inode) || offset != 0)
		return -EINVAL;

	i_lfo = f2fs_get_lfo_info(inode);
	if (IS_ERR(i_lfo)) {
		err = PTR_ERR(i_lfo);
		return err;
	}

	err = inode_newsize_ok(inode, (len));
	if (err)
		return err;

	err = f2fs_convert_inline_inode(inode);
	if (err)
		return err;

	f2fs_balance_fs(sbi, true);

	map.m_lblk = 0;
	sec_blks = CAP_BLKS_PER_SEC(sbi);
	pg_len = roundup(DIV_ROUND_UP(len, PAGE_SIZE), sec_blks);

	down_write(&lfo_info->curseg_rwsem);
	while (pg_len > 0) {
		nr_secs = DIV_ROUND_UP(pg_len, sec_blks);
		if (!has_enough_free_secs_for_lfo(sbi, nr_secs)) {
			err = -ENOSPC;
			goto out;
		}

		err = alloc_lfo_secs(sbi, &secno, &nr_secs, i_lfo->level);
		if (err)
			goto out;

		tmp.ofs = secno;
		tmp.len = nr_secs;

		segno = GET_SEG_FROM_SEC(sbi, secno);
		for (i = 0; i < nr_secs; i++) {
			set_curseg_lfo(sbi, segno + (i * SEGS_PER_SEC(sbi)));
			map.m_len = sec_blks;
			map.m_seg_type = CURSEG_COLD_DATA_LFO;

			err = f2fs_map_blocks(inode, &map, F2FS_GET_BLOCK_PRE_DIO);
			file_dont_truncate(inode);
			reset_curseg_fields_lfo(sbi);
			if (map.m_len) {
				tmp.ofs++;
				tmp.len--;
				expanded += map.m_len;
				pg_len -= map.m_len;
				map.m_lblk += map.m_len;
			}

			if (map.m_len != sec_blks)
				err = -EIO;

			if (err)
				goto out;
		}
	}

out:
	up_write(&lfo_info->curseg_rwsem);
	if (tmp.len) {
		segno = GET_SEG_FROM_SEC(sbi, tmp.ofs);

		for (i = 0; i < tmp.len * SEGS_PER_SEC(sbi); i++)
			__set_test_and_free(sbi, segno + i, true);
	}

	if (err)
		new_size = expanded << PAGE_SHIFT;
	else
		new_size = len;

	if (new_size > i_size_read(inode))
		f2fs_i_size_write(inode, new_size);

	if (!err) {
		i_lfo->flags |= F2FS_LFO_CONCRETE_FL;
		f2fs_update_lfo_context(inode);
	}

	return err;
}

int f2fs_ioc_set_lfo_file(struct file *filp, unsigned long arg)
{
	struct inode *inode = file_inode(filp);
	struct f2fs_sb_info *sbi = F2FS_I_SB(inode);
	struct lfo_inode_info *i_lfo;
	__u32 level;
	int ret = 0;

	if (!capable(CAP_SYS_ADMIN))
		return -EPERM;

	if (f2fs_readonly(sbi->sb))
		return -EROFS;

	if (is_sbi_flag_set(sbi, SBI_CP_DISABLED))
		return -EINVAL;

	if (f2fs_lfs_mode(sbi))
		return -EINVAL;

	if (is_sbi_flag_set(sbi, SBI_NEED_FSCK))
		return -EFSCORRUPTED;

	if (get_user(level, (__u32 __user *)arg))
		return -EFAULT;

	if (level >= LFO_LEVEL_MAX)
		return -EINVAL;

	/* LFO v1.0, only LEVEL_HIGH is supported */
	if (level < LFO_LEVEL_HIGH)
		return -EINVAL;

	ret = mnt_want_write_file(filp);
	if (ret)
		return ret;

	inode_lock(inode);

	if (!S_ISREG(inode->i_mode) || f2fs_is_atomic_file(inode) ||
			f2fs_is_pinned_file(inode) || IS_SWAPFILE(inode)) {
		ret = -EINVAL;
		goto out;
	}

	ret = filemap_write_and_wait_range(inode->i_mapping, 0, LLONG_MAX);
	if (ret)
		goto out;

	if (f2fs_has_compressed_data(inode)) {
		ret = -EINVAL;
		goto out;
	}

	if (IS_IMMUTABLE(inode)) {
		ret = -EPERM;
		goto out;
	}

	if (f2fs_should_update_outplace(inode, NULL)) {
		ret = -EINVAL;
		goto out;
	}

	ret = f2fs_convert_inline_inode(inode);
	if (ret)
		goto out;

	i_lfo = f2fs_get_lfo_info(inode);
	if (IS_ERR(i_lfo) && PTR_ERR(i_lfo) != -ENODATA) {
		ret = PTR_ERR(i_lfo);
		goto out;
	}

	ret = f2fs_set_lfo_inode(inode, level, IS_ERR(i_lfo) ? NULL : i_lfo);
	if (ret)
		goto out;

	f2fs_update_time(sbi, REQ_TIME);
out:
	inode_unlock(inode);
	mnt_drop_write_file(filp);
	return ret;
}

int f2fs_ioc_get_lfo_file(struct file *filp, unsigned long arg)
{
	struct inode *inode = file_inode(filp);
	struct lfo_inode_info *i_lfo;
	struct f2fs_lfo_context ctx;

	inode_lock_shared(inode);

	i_lfo = LFO_II(inode);
	if (!i_lfo) {
		inode_unlock_shared(inode);
		return -ENODATA;
	}

	ctx.version = cpu_to_le32(i_lfo->version);
	ctx.flags = cpu_to_le32(i_lfo->flags);
	ctx.level = cpu_to_le32(i_lfo->level);
	ctx.mig_count = cpu_to_le32(i_lfo->mig_count);

	inode_unlock_shared(inode);

	if (copy_to_user((struct f2fs_lfo_context __user *)arg, &ctx,
				sizeof(ctx)))
		return -EFAULT;

	return 0;
}

int f2fs_enable_lfo_alloc(struct f2fs_sb_info *sbi)
{
	struct f2fs_lfo_info *lfo_info = LFO_I(sbi);
	struct free_segmap_info *free_i = FREE_I(sbi);
	unsigned int secno, next, end_secno, len;
	int err = 0;

	if (lfo_info->enable_alloc)
		return 0;

	if (lfo_info->nr_secs == 0)
		return -ENOSPC;

	secno = GET_SECNO(sbi, lfo_info->start_blkaddr);
	end_secno = GET_SECNO(sbi, lfo_info->end_blkaddr);

	spin_lock(&free_i->segmap_lock);

	lfo_info->nr_free_secs = 0;
	while (secno < end_secno) {
		secno = find_next_zero_bit(free_i->free_secmap, end_secno, secno);
		next = find_next_bit(free_i->free_secmap, end_secno, secno);

		len = next - secno;
		if (len == 0)
			break;

		lfo_info->nr_free_secs += len;
		secno = next;
	}

	if (free_segments(sbi) - (lfo_info->nr_free_secs * SEGS_PER_SEC(sbi))
			< (reserved_segments(sbi) * 2)) {
		err = -ENOSPC;
		lfo_info->enable_alloc = false;
		lfo_info->nr_free_secs = 0;
	} else {
		lfo_info->enable_alloc = true;
	}
	spin_unlock(&free_i->segmap_lock);

	return err;
}

void f2fs_disable_lfo_alloc(struct f2fs_sb_info *sbi)
{
	struct f2fs_lfo_info *lfo_info = LFO_I(sbi);

	lfo_info->nr_free_secs = 0;
	lfo_info->enable_alloc = false;
}

int __init f2fs_create_lfo_inode_info_cache(void)
{
	lfo_i_info_slab = f2fs_kmem_cache_create("f2fs_lfo_inode_info",
			sizeof(struct lfo_inode_info));
	return lfo_i_info_slab ? 0 : -ENOMEM;
}

void f2fs_destroy_lfo_inode_info_cache(void)
{
	kmem_cache_destroy(lfo_i_info_slab);
}

int f2fs_init_lfo_info(struct f2fs_sb_info *sbi)
{
	struct f2fs_lfo_info *lfo_info;

	if (sbi->lfo_info)
		return 0;

	lfo_info = f2fs_kzalloc(sbi, sizeof(struct f2fs_lfo_info), GFP_KERNEL);
	if (!lfo_info)
		return -ENOMEM;

	lfo_info->nr_free_secs = 0;
	lfo_info->nr_secs = LFO_SIZE / F2FS_BLKSIZE / BLKS_PER_SEC(sbi);
	lfo_info->end_blkaddr = MAX_BLKADDR(sbi);
	lfo_info->start_blkaddr = MAX_BLKADDR(sbi) -
			(lfo_info->nr_secs * BLKS_PER_SEC(sbi));
	if (lfo_info->start_blkaddr < MAIN_BLKADDR(sbi)) {
		lfo_info->start_blkaddr = lfo_info->end_blkaddr;
		lfo_info->nr_secs = 0;
	}
	lfo_info->enable_alloc = false;
	lfo_info->abort = 0;
	spin_lock_init(&lfo_info->lock);
	init_rwsem(&lfo_info->curseg_rwsem);
	sbi->lfo_info = lfo_info;

	return 0;
}

void f2fs_destroy_lfo_info(struct f2fs_sb_info *sbi)
{
	struct f2fs_lfo_info *lfo_info = LFO_I(sbi);

	if (!lfo_info)
		return;

	sbi->lfo_info = NULL;
	kfree(lfo_info);
}

void f2fs_lfo_remount_ro(struct f2fs_sb_info *sbi)
{
	struct f2fs_lfo_info *lfo_info = LFO_I(sbi);

	spin_lock(&lfo_info->lock);
	f2fs_disable_lfo_alloc(sbi);
	spin_unlock(&lfo_info->lock);
}
