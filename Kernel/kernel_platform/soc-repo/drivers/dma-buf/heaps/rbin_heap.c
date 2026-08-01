// SPDX-License-Identifier: GPL-2.0
/*
 * DMABUF Rbin heap exporter for Samsung
 *
 * Copyright (c) 2021 Samsung Electronics Co., Ltd.
 */

#include <linux/dma-buf.h>
#include <linux/dma-mapping.h>
#include <linux/dma-heap.h>
#include <linux/err.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_reserved_mem.h>
#include <linux/scatterlist.h>

#include "rbinregion.h"
#include "deferred-free-helper.h"
#include "qcom_dt_parser.h"
#include "qcom_sg_ops.h"

#define RBINHEAP_PREFIX "[RBIN-HEAP] "
#define perrfn(format, arg...) \
	pr_err(RBINHEAP_PREFIX "%s: " format "\n", __func__, ##arg)

#define perrdev(dev, format, arg...) \
	dev_err(dev, RBINHEAP_PREFIX format "\n", ##arg)

static struct dma_heap *rbin_cached_dma_heap;
static struct dma_heap *rbin_uncached_dma_heap;

static void rbin_heap_free(struct qcom_sg_buffer *buffer)
{
	struct sg_table *table = &buffer->sg_table;
	struct scatterlist *sg;
	int i;

	for_each_sg(table->sgl, sg, table->nents, i)
		free_rbin_page(sg_page(sg));
	sub_rbin_stat(buffer->len >> PAGE_SHIFT, ALLOCED_PAGES);
	sg_free_table(table);
	kfree(buffer);
}

static struct dma_buf *rbin_heap_allocate(struct dma_heap *heap,
					  unsigned long len, u32 fd_flags,
					  u64 heap_flags, bool uncached)
{
	struct qcom_sg_buffer *buffer;
	DEFINE_DMA_BUF_EXPORT_INFO(exp_info);
	unsigned long size_remain;
	unsigned long last_size;
	struct dma_buf *dmabuf;
	struct sg_table *table;
	struct scatterlist *sg;
	struct list_head pages;
	struct page *page, *tmp_page;
	int i = 0;
	int ret = -ENOMEM;

	size_remain = last_size = PAGE_ALIGN(len);
	if (size_remain >> PAGE_SHIFT > get_rbin_available())
		return ERR_PTR(ret);

	buffer = kzalloc(sizeof(*buffer), GFP_KERNEL);
	if (!buffer)
		return ERR_PTR(-ENOMEM);

	qcom_sg_buffer_init(buffer);
	buffer->heap = heap;
	buffer->len = len;
	buffer->uncached = uncached;
	buffer->free = rbin_heap_free;

	INIT_LIST_HEAD(&pages);
	while (size_remain > 0) {
		/*
		 * Avoid trying to allocate memory if the process
		 * has been killed by SIGKILL
		 */
		if (fatal_signal_pending(current)) {
			perrfn("Fatal signal pending pid #%d", current->pid);
			ret = -EINTR;
			goto free_buffer;
		}

		page = alloc_rbin_page_from_pool(size_remain);
		if (!page) {
			page = alloc_rbin_page(size_remain, &last_size);
			if (IS_ERR(page))
				goto free_buffer;
		}
		list_add_tail(&page->lru, &pages);
		size_remain -= page_private(page);
		i++;
	}

	table = &buffer->sg_table;
	if (sg_alloc_table(table, i, GFP_KERNEL)) {
		ret = PTR_ERR(buffer);
		perrfn("sg_alloc_table failed %d\n", ret);
		goto free_buffer;
	}

	sg = table->sgl;
	list_for_each_entry_safe(page, tmp_page, &pages, lru) {
		sg_set_page(sg, page, page_private(page), 0);
		sg = sg_next(sg);
		list_del(&page->lru);
	}

	/*
	 * For uncached buffers, we need to initially flush cpu cache, since
	 * the __GFP_ZERO on the allocation means the zeroing was done by the
	 * cpu and thus it is likely cached. Map (and implicitly flush) and
	 * unmap it now so we don't get corruption later on.
	 */
	if (buffer->uncached) {
		dma_map_sgtable(dma_heap_get_dev(heap), table, DMA_BIDIRECTIONAL, 0);
		dma_unmap_sgtable(dma_heap_get_dev(heap), table, DMA_BIDIRECTIONAL, 0);
	}

	buffer->vmperm = mem_buf_vmperm_alloc(table, qcom_sg_release,
					      &buffer->kref);

	if (IS_ERR(buffer->vmperm)) {
		ret = PTR_ERR(buffer->vmperm);
		perrfn("vmperm error %d\n", ret);
		goto free_sg;
	}

	/* create the dmabuf */
	exp_info.exp_name = dma_heap_get_name(heap);
	exp_info.size = buffer->len;
	exp_info.flags = fd_flags;
	exp_info.priv = buffer;
	dmabuf = mem_buf_dma_buf_export(&exp_info, &qcom_sg_buf_ops);

	if (IS_ERR(dmabuf)) {
		ret = PTR_ERR(dmabuf);
		goto vmperm_release;
	}
	add_rbin_stat(buffer->len >> PAGE_SHIFT, ALLOCED_PAGES);

	return dmabuf;

vmperm_release:
	mem_buf_vmperm_free(buffer->vmperm);
free_sg:
	sg_free_table(table);
free_buffer:
	list_for_each_entry_safe(page, tmp_page, &pages, lru)
		free_rbin_page(page);
	kfree(buffer);

	return ERR_PTR(ret);
}

/* Dummy function to be used until we can call coerce_mask_and_coherent */
static struct dma_buf *rbin_heap_allocate_not_initialized(struct dma_heap *heap,
							  unsigned long len,
							  u32 fd_flags,
							  u64 heap_flags)
{
	return ERR_PTR(-EBUSY);
}

static struct dma_buf *rbin_cached_heap_allocate(struct dma_heap *heap,
					         unsigned long len,
					         u32 fd_flags,
					         u64 heap_flags)
{
	return rbin_heap_allocate(heap, len, fd_flags, heap_flags, false);
}

static struct dma_heap_ops rbin_cached_heap_ops = {
	.allocate = rbin_heap_allocate_not_initialized,
};

static struct dma_buf *rbin_uncached_heap_allocate(struct dma_heap *heap,
					           unsigned long len,
					           u32 fd_flags,
					           u64 heap_flags)
{
	return rbin_heap_allocate(heap, len, fd_flags, heap_flags, true);
}

static struct dma_heap_ops rbin_uncached_heap_ops = {
	/* After rbin_heap_create is complete, we will swap this */
	.allocate = rbin_heap_allocate_not_initialized,
};

#define RBIN_CORE_NUM_FIRST 0
#define RBIN_CORE_NUM_LAST 3

int add_rbin_heap(struct platform_heap *heap_data)
{
	struct dma_heap_export_info exp_info = { .priv = NULL, };

	if (!heap_data->base) {
		perrdev(heap_data->dev, "memory-region has no base");
		return -ENODEV;
	}

	if (!heap_data->size) {
		perrdev(heap_data->dev, "memory-region has no size");
		return -ENOMEM;
	}

	set_rbin_cpumask(RBIN_CORE_NUM_FIRST, RBIN_CORE_NUM_LAST);
	if (init_rbinregion(heap_data->base, heap_data->size)) {
		perrdev(heap_data->dev, "failed to init rbinregion");
		return -ENOMEM;
	}
	pr_info("%s created %s\n", __func__, heap_data->name);

	exp_info.name = "qcom,camera";
	exp_info.ops = &rbin_cached_heap_ops;
	rbin_cached_dma_heap = dma_heap_add(&exp_info);
	if (IS_ERR(rbin_cached_dma_heap)) {
		perrdev(heap_data->dev, "failed to dma_heap_add camera");
		return PTR_ERR(rbin_cached_dma_heap);
	}

	exp_info.name = "qcom,camera-uncached";
	exp_info.ops = &rbin_uncached_heap_ops;
	rbin_uncached_dma_heap = dma_heap_add(&exp_info);
	if (IS_ERR(rbin_uncached_dma_heap)) {
		perrdev(heap_data->dev, "failed to dma_heap_add camera-uncached");
		return PTR_ERR(rbin_uncached_dma_heap);
	}

	dma_coerce_mask_and_coherent(dma_heap_get_dev(rbin_uncached_dma_heap), DMA_BIT_MASK(64));
	mb(); /* make sure we only set allocate after dma_mask is set */
	rbin_cached_heap_ops.allocate = rbin_cached_heap_allocate;
	rbin_uncached_heap_ops.allocate = rbin_uncached_heap_allocate;
	pr_info("%s done\n", __func__);

	return 0;
}
