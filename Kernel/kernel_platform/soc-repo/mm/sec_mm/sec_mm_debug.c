// SPDX-License-Identifier: GPL-2.0
/*
 * sec_mm/
 *
 * Copyright (C) 2024 Samsung Electronics
 *
 */

#include <linux/dma-heap.h>
#include <linux/mm.h>
#include <linux/ratelimit.h>
#include <linux/vmalloc.h>
#include <linux/sec_mm.h>
#include <linux/sched/cputime.h>
#include <linux/sched/clock.h>
#include <trace/events/mmap.h>
#include <trace/events/oom.h>
#include <trace/events/samsung.h>
#include <trace/hooks/dmabuf.h>
#include <trace/hooks/mm.h>

DEFINE_RATELIMIT_STATE(dump_tasks_rs, 5 * HZ, 1);
#ifdef CONFIG_SEC_MM_DUMP_DMABUF_TASKS
DEFINE_RATELIMIT_STATE(dma_buf_tasks_rs, 10 * HZ, 1);
#endif

static void sec_mm_alloc_contig_range_not_isolated(void *data,
		unsigned long start, unsigned end)
{
	pr_info_ratelimited("alloc_contig_range: [%lx, %x) PFNs busy\n",
			start, end);
}

static void sec_mm_alloc_pages_slowpath_start(void *data, u64 *stime)
{
	u64 utime;

	task_cputime(current, &utime, stime);
}

static void sec_mm_alloc_pages_slowpath_end(void *data, gfp_t *gfp,
		unsigned int order, unsigned long jiffies_start, u64 start,
		unsigned long did_some_progress, unsigned long pages_reclaimed,
		int retry)
{
	u64 utime, cputime, end;

	task_cputime(current, &utime, &end);
	cputime = (end - start) / NSEC_PER_MSEC;
	if (cputime < 256)
		return;

	pr_info("alloc stall: timeJS(ms):%u|%llu rec:%lu|%lu ret:%d o:%d gfp:%#x(%pGg) AaiFai:%lukB|%lukB|%lukB|%lukB\n",
			jiffies_to_msecs(jiffies - jiffies_start), cputime,
			did_some_progress, pages_reclaimed, retry, order, *gfp, gfp,
			K(global_node_page_state(NR_ACTIVE_ANON)),
			K(global_node_page_state(NR_INACTIVE_ANON)),
			K(global_node_page_state(NR_ACTIVE_FILE)),
			K(global_node_page_state(NR_INACTIVE_FILE)));
}

static void sec_mm_dma_heap_buffer_alloc_start(void *data,
		const char *name, size_t len, u32 fd_flags, u64 heap_flags)
{
	tracing_mark_begin("%s(%s, %zu, 0x%x, 0x%llx)", "dma-buf_alloc",
			name, len, fd_flags, heap_flags);
}

static void sec_mm_dma_heap_buffer_alloc_end(void *data,
		const char *name, size_t len)
{
	tracing_mark_end();
}

static void sec_mm_tracing_mark_begin(struct file *file, pgoff_t pgoff,
		unsigned int size, bool sync)
{
	char buf[TRACING_MARK_BUF_SIZE], *path;

	if (!trace_tracing_mark_write_enabled())
		return;

	path = file_path(file, buf, TRACING_MARK_BUF_SIZE);
	if (IS_ERR(path)) {
		sprintf(buf, "file_path failed(%ld)", PTR_ERR(path));
		path = buf;
	}
	tracing_mark_begin("%d , %s , %lu , %d", sync, path, pgoff, size);
}

static void sec_mm_filemap_fault_start(void *data,
		struct file *file, pgoff_t pgoff)
{
	sec_mm_tracing_mark_begin(file, pgoff, 1, true);
}

static void sec_mm_filemap_fault_end(void *data,
		struct file *file, pgoff_t pgoff)
{
	tracing_mark_end();
}

static void sec_mm_page_cache_readahead_start(void *data,
		struct file *file, pgoff_t pgoff, unsigned int size, bool sync)
{
	sec_mm_tracing_mark_begin(file, pgoff, size, sync);
}

static void sec_mm_page_cache_readahead_end(void *data,
		struct file *file, pgoff_t pgoff)
{
	tracing_mark_end();
}

static void sec_mm_show_mem(void *data, unsigned int filter, nodemask_t *nodes)
{
	long dma_heap_pool_size_kb;

	pr_info("%s: %lu kB\n", "VmallocUsed", K(vmalloc_nr_pages()));

	if (in_interrupt())
		return;

	dma_heap_pool_size_kb = dma_heap_try_get_pool_size_kb();
	if (dma_heap_pool_size_kb >= 0)
		pr_info("%s: %ld kB\n", "DmaHeapPool", dma_heap_pool_size_kb);

	if (__ratelimit(&dump_tasks_rs))
		mm_debug_dump_tasks();

#ifdef CONFIG_SEC_MM_DUMP_DMABUF_TASKS
	if (__ratelimit(&dma_buf_tasks_rs))
		mm_debug_dump_dma_buf_tasks();
#endif
}

static void sec_mm_meminfo(void *data, struct seq_file *m)
{
	long dma_heap_pool_size_kb = dma_heap_try_get_pool_size_kb();

	if (dma_heap_pool_size_kb >= 0)
		show_val_meminfo(m, "DmaHeapPool", dma_heap_pool_size_kb);
}

static void sec_mm_warn_alloc_show_mem_bypass(void *data, bool *bypass)
{
	static DEFINE_RATELIMIT_STATE(show_mem_rs, HZ, 1);

	if (!__ratelimit(&show_mem_rs))
		*bypass = true;
}

static void sec_mm_warn_alloc_tune_ratelimit(void *data,
		struct ratelimit_state *rs)
{
	rs->interval = 5*HZ;
	rs->burst = 2;
}

static void sec_mm_vm_unmapped_area(void *data,
		unsigned long addr, struct vm_unmapped_area_info *info)
{
	if (!IS_ERR_VALUE(addr))
		return;

	pr_warn_ratelimited("%s err:%ld total_vm:0x%lx flags:0x%lx len:0x%lx low:0x%lx high:0x%lx mask:0x%lx offset:0x%lx\n",
			__func__, addr, current->mm->total_vm, info->flags,
			info->length, info->low_limit, info->high_limit,
			info->align_mask, info->align_offset);
}

struct oom_victim_info {
	u64 ts_nsec;
	pid_t pid;
	pid_t tgid;
};

#define MARK_OOM_VICTIM_INFO 10
#define EXIT_OOM_VICTIM_INFO 10

static struct oom_victim_info mark_oom_victim_info[MARK_OOM_VICTIM_INFO];
static struct oom_victim_info exit_oom_victim_info[EXIT_OOM_VICTIM_INFO];

static atomic_t mark_oom_victim_idx = ATOMIC_INIT(0);
static atomic_t exit_oom_victim_idx = ATOMIC_INIT(0);

static void save_oom_victim_info(struct task_struct *task,
		struct oom_victim_info *infos, int max, atomic_t *atomic_idx)
{
	struct oom_victim_info *info;
	int idx, next_idx;

	do {
		idx = atomic_read(atomic_idx);
		next_idx = (idx + 1) % max;
	} while (atomic_cmpxchg(atomic_idx, idx, next_idx) != idx);

	info = &infos[idx];
	info->ts_nsec = local_clock();
	info->pid = task->pid;
	info->tgid = task->tgid;
}

static void sec_mark_oom_victim(void *data, struct task_struct *task, uid_t uid)
{
	save_oom_victim_info(task, mark_oom_victim_info,
			MARK_OOM_VICTIM_INFO, &mark_oom_victim_idx);
}

static void sec_exit_oom_victim(void *data, struct task_struct *task)
{
	save_oom_victim_info(task, exit_oom_victim_info,
			EXIT_OOM_VICTIM_INFO, &exit_oom_victim_idx);
}

static void show_oom_victim_info(struct oom_victim_info *infos,
		int max, atomic_t *atomic_idx)
{
	int idx, oldest_idx;
	struct oom_victim_info *info;
	u64 ts_time;
	unsigned long ts_rem;
	int cnt = 0;

	oldest_idx = atomic_read(atomic_idx);
	idx = oldest_idx;
	do {
		info = &infos[idx];
		ts_time = info->ts_nsec;
		if (!ts_time)
			continue;
		ts_rem = do_div(ts_time, 1000000000);
		pr_info("[%d] %5lu.%06lu pid: %d tgid: %d\n",
			cnt, (unsigned long)ts_time, ts_rem / 1000, info->pid,
			info->tgid);
		cnt++;
		idx = (idx + 1) % max;
	} while (idx != oldest_idx);
}

static void sec_oom_killer_disable(void *data, int oom_victims)
{
	pr_info("oom_victim: %d\n", oom_victims);
	pr_info("mark_oom_victim list (oldest first)\n");
	show_oom_victim_info(mark_oom_victim_info,
			MARK_OOM_VICTIM_INFO, &mark_oom_victim_idx);
	pr_info("exit_oom_victim list (oldest first)\n");
	show_oom_victim_info(exit_oom_victim_info,
			EXIT_OOM_VICTIM_INFO, &exit_oom_victim_idx);
}

void init_sec_mm_debug(void)
{
	register_trace_android_vh_alloc_contig_range_not_isolated(
			sec_mm_alloc_contig_range_not_isolated, NULL);
	register_trace_android_vh_alloc_pages_slowpath_start(
			sec_mm_alloc_pages_slowpath_start, NULL);
	register_trace_android_vh_alloc_pages_slowpath_end(
			sec_mm_alloc_pages_slowpath_end, NULL);
	register_trace_android_vh_dma_heap_buffer_alloc_start(
			sec_mm_dma_heap_buffer_alloc_start, NULL);
	register_trace_android_vh_dma_heap_buffer_alloc_end(
			sec_mm_dma_heap_buffer_alloc_end, NULL);
	register_trace_android_vh_filemap_fault_start(
			sec_mm_filemap_fault_start, NULL);
	register_trace_android_vh_filemap_fault_end(
			sec_mm_filemap_fault_end, NULL);
	register_trace_android_vh_page_cache_readahead_start(
			sec_mm_page_cache_readahead_start, NULL);
	register_trace_android_vh_page_cache_readahead_end(
			sec_mm_page_cache_readahead_end, NULL);
	register_trace_android_vh_meminfo_proc_show(sec_mm_meminfo, NULL);
	register_trace_android_vh_warn_alloc_show_mem_bypass(
			sec_mm_warn_alloc_show_mem_bypass, NULL);
	register_trace_android_vh_warn_alloc_tune_ratelimit(
			sec_mm_warn_alloc_tune_ratelimit, NULL);
	register_trace_prio_android_vh_show_mem(sec_mm_show_mem, NULL, 0);
	register_trace_vm_unmapped_area(sec_mm_vm_unmapped_area, NULL);
	register_trace_mark_victim(sec_mark_oom_victim, NULL);
	register_trace_android_vh_exit_oom_victim(
			sec_exit_oom_victim, NULL);
	register_trace_android_vh_oom_killer_disable(
			sec_oom_killer_disable, NULL);
}

void exit_sec_mm_debug(void)
{
	unregister_trace_android_vh_alloc_contig_range_not_isolated(
			sec_mm_alloc_contig_range_not_isolated, NULL);
	unregister_trace_android_vh_alloc_pages_slowpath_start(
			sec_mm_alloc_pages_slowpath_start, NULL);
	unregister_trace_android_vh_alloc_pages_slowpath_end(
			sec_mm_alloc_pages_slowpath_end, NULL);
	unregister_trace_android_vh_dma_heap_buffer_alloc_start(
			sec_mm_dma_heap_buffer_alloc_start, NULL);
	unregister_trace_android_vh_dma_heap_buffer_alloc_end(
			sec_mm_dma_heap_buffer_alloc_end, NULL);
	unregister_trace_android_vh_filemap_fault_start(
			sec_mm_filemap_fault_start, NULL);
	unregister_trace_android_vh_filemap_fault_end(
			sec_mm_filemap_fault_end, NULL);
	unregister_trace_android_vh_page_cache_readahead_start(
			sec_mm_page_cache_readahead_start, NULL);
	unregister_trace_android_vh_page_cache_readahead_end(
			sec_mm_page_cache_readahead_end, NULL);
	unregister_trace_android_vh_show_mem(sec_mm_show_mem, NULL);
	unregister_trace_android_vh_meminfo_proc_show(sec_mm_meminfo, NULL);
	unregister_trace_android_vh_warn_alloc_show_mem_bypass(
			sec_mm_warn_alloc_show_mem_bypass, NULL);
	unregister_trace_android_vh_warn_alloc_tune_ratelimit(
			sec_mm_warn_alloc_tune_ratelimit, NULL);
	unregister_trace_vm_unmapped_area(sec_mm_vm_unmapped_area, NULL);
	unregister_trace_mark_victim(sec_mark_oom_victim, NULL);
	unregister_trace_android_vh_exit_oom_victim(
			sec_exit_oom_victim, NULL);
	unregister_trace_android_vh_oom_killer_disable(
			sec_oom_killer_disable, NULL);
}
