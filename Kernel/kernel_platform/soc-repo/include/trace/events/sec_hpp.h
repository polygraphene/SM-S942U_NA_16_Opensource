#undef TRACE_SYSTEM
#define TRACE_SYSTEM sec_hpp

#if !defined(_TRACE_HPP_H) || defined(TRACE_HEADER_MULTI_READ)
#define _TRACE_HPP_H

#include <linux/mm.h>
#include <linux/mmzone.h>
#include <linux/tracepoint.h>
#include <trace/events/mmflags.h>

#ifdef CREATE_TRACE_POINTS
/*
 * Static analysis tool CPP-CHECK cannot handle ternary operator.
 * Especially following pattern in the TP_STRUCT__entry 
 *     __string(varname, 'ternary operator in here') 
 * Use zone_name_from_page inline function instead of ternary operator
 * 
 * Also, the function definition is protected with CREATE_TRACE_POINTS to avoid redefinition error.
 */
static __always_inline const char *zone_name_from_page(const struct page *page) {
	int zidx = page ? page_zonenum(page) : 0;
	return contig_page_data.node_zones[zidx].name;
}
#endif /* CREATE_TRACE_POINTS */

TRACE_EVENT(hpp_khppd_wakeup,

	TP_PROTO(enum zone_type zidx,
		int nr_hpage,
		int nr_hpage_nonzero,
		int nr_hpage_limit),

	TP_ARGS(zidx, nr_hpage, nr_hpage_nonzero, nr_hpage_limit),

	TP_STRUCT__entry(
		__field(int, zidx)
		__string(zonename, contig_page_data.node_zones[zidx].name)
		__field(int, nr_hpage)
		__field(int, nr_hpage_nonzero)
		__field(int, nr_hpage_limit)
	),

	TP_fast_assign(
		__entry->zidx = zidx;
		__assign_str(zonename);
		__entry->nr_hpage = nr_hpage;
		__entry->nr_hpage_nonzero = nr_hpage_nonzero;
		__entry->nr_hpage_limit = nr_hpage_limit;
	),

	TP_printk("zone=%s nr_hugepages=%d nr_hugepages_nonzero=%d nr_hugepages_limit=%d",
			__get_str(zonename),
			__entry->nr_hpage,
			__entry->nr_hpage_nonzero,
			__entry->nr_hpage_limit)
);

TRACE_EVENT(hpp_khppd_allocate,

	TP_PROTO(struct page *page, gfp_t gfp),

	TP_ARGS(page, gfp),

	TP_STRUCT__entry(
		__field(unsigned long, pfn)
		__string(zonename, zone_name_from_page(page))
		__field(unsigned long, gfp_flags)
		__field(int, migratetype)
		__field(int, zone_free_hpages)
	),

	TP_fast_assign(
		enum zone_type zidx = page ? page_zonenum(page) : 0;
		struct zone *zone = &contig_page_data.node_zones[zidx];
		__entry->pfn = page ? page_to_pfn(page) : -1UL;
		__entry->gfp_flags = (__force unsigned long)gfp;
		__entry->migratetype = page ? get_pageblock_migratetype(page) : 0;
		__assign_str(zonename);
		__entry->zone_free_hpages = (int)(zone->free_area[9].nr_free + zone->free_area[10].nr_free * 2);
	),

	TP_printk("page=%pK pfn=%lx pg_zone=%s gfp=%s migratetype=%d zone_free_hugepages=%d",
		__entry->pfn == -1UL ? NULL : pfn_to_page(__entry->pfn),
		__entry->pfn,
		__get_str(zonename),
		show_gfp_flags(__entry->gfp_flags),
		__entry->migratetype,
		__entry->zone_free_hpages)
);

TRACE_EVENT(hpp_khppd_start,

	TP_PROTO(enum zone_type zidx,
		int nr_hpage_to_fill,
		int nr_hpage,
		int nr_hpage_nonzero),

	TP_ARGS(zidx, nr_hpage_to_fill, nr_hpage, nr_hpage_nonzero),

	TP_STRUCT__entry(
		__field(int, zidx)
		__string(zonename, contig_page_data.node_zones[zidx].name)
		__field(int, nr_hpage_to_fill)
		__field(int, nr_hpage)
		__field(int, nr_hpage_nonzero)
		__field(int, zone_free_hpages)
	),

	TP_fast_assign(
		struct zone *zone = &contig_page_data.node_zones[zidx];
		__entry->zidx = zidx;
		__entry->nr_hpage_to_fill = nr_hpage_to_fill;
		__entry->nr_hpage = nr_hpage;
		__entry->nr_hpage_nonzero = nr_hpage_nonzero;
		__assign_str(zonename);
		__entry->zone_free_hpages = (int)(zone->free_area[9].nr_free + zone->free_area[10].nr_free * 2);
	),

	TP_printk("zone=%s nr_hugepages_to_fill=%d nr_hugepages=%d nr_hugepages_nonzero=%d zone_free_hpages=%d",
			__get_str(zonename),
			__entry->nr_hpage_to_fill,
			__entry->nr_hpage,
			__entry->nr_hpage_nonzero,
			__entry->zone_free_hpages)
);

TRACE_EVENT(hpp_khppd_end,

	TP_PROTO(enum zone_type zidx,
		int nr_hpage,
		int nr_hpage_nonzero,
		int refilled,
		const char *fhp_result),

	TP_ARGS(zidx, nr_hpage, nr_hpage_nonzero, refilled, fhp_result),

	TP_STRUCT__entry(
		__field(int, zidx)
		__string(zonename, contig_page_data.node_zones[zidx].name)
		__field(int, nr_hpage)
		__field(int, nr_hpage_nonzero)
		__field(int, refilled)
		__field(const char *, fhp_result)
		__field(int, zone_free_hpages)
	),

	TP_fast_assign(
		struct zone *zone = &contig_page_data.node_zones[zidx];
		__entry->zidx = zidx;
		__entry->nr_hpage = nr_hpage;
		__entry->nr_hpage_nonzero = nr_hpage_nonzero;
		__entry->refilled = refilled;
		__entry->fhp_result = fhp_result;
		__assign_str(zonename);
		__entry->zone_free_hpages = (int)(zone->free_area[9].nr_free + zone->free_area[10].nr_free * 2);
	),

	TP_printk("zone=%s result=%s refilled=%d nr_hugepages=%d nr_hugepages_nonzero=%d zone_free_hpages=%d",
		__get_str(zonename),
		__entry->fhp_result,
		__entry->refilled,
		__entry->nr_hpage,
		__entry->nr_hpage_nonzero,
		__entry->zone_free_hpages)
);

TRACE_EVENT(hpp_shrinker_start,

	TP_PROTO(enum zone_type zidx,
		int nr_hpage,
		int nr_hpage_nonzero,
		int nr_hpage_limit),

	TP_ARGS(zidx, nr_hpage, nr_hpage_nonzero, nr_hpage_limit),

	TP_STRUCT__entry(
		__field(int, zidx)
		__string(zonename, contig_page_data.node_zones[zidx].name)
		__field(int, nr_hpage)
		__field(int, nr_hpage_nonzero)
		__field(int, nr_hpage_limit)
		__field(int, zone_free_hpages)
	),

	TP_fast_assign(
		struct zone *zone = &contig_page_data.node_zones[zidx];
		__entry->zidx = zidx;
		__entry->nr_hpage = nr_hpage;
		__entry->nr_hpage_nonzero = nr_hpage_nonzero;
		__entry->nr_hpage_limit = nr_hpage_limit;
		__assign_str(zonename);
		__entry->zone_free_hpages = (int)(zone->free_area[9].nr_free + zone->free_area[10].nr_free * 2);
	),

	TP_printk("zone=%s nr_hugepages=%d nr_hugepages_nonzero=%d nr_hugepages_limit=%d zone_free_hugepages=%d",
			__get_str(zonename),
			__entry->nr_hpage,
			__entry->nr_hpage_nonzero,
			__entry->nr_hpage_limit,
			__entry->zone_free_hpages)
);

TRACE_EVENT(hpp_shrinker_end,

	TP_PROTO(enum zone_type zidx,
		int nr_hpage,
		int nr_hpage_nonzero),

	TP_ARGS(zidx, nr_hpage, nr_hpage_nonzero),

	TP_STRUCT__entry(
		__field(int, zidx)
		__string(zonename, contig_page_data.node_zones[zidx].name)
		__field(int, nr_hpage)
		__field(int, nr_hpage_nonzero)
		__field(int, zone_free_hpages)
	),

	TP_fast_assign(
		struct zone *zone = &contig_page_data.node_zones[zidx];
		__entry->zidx = zidx;
		__entry->nr_hpage = nr_hpage;
		__entry->nr_hpage_nonzero = nr_hpage_nonzero;
		__assign_str(zonename);
		__entry->zone_free_hpages = (int)(zone->free_area[9].nr_free + zone->free_area[10].nr_free * 2);
	),

	TP_printk("zone=%s nr_hugepages=%d nr_hugepages_nonzero=%d zone_free_hugepages=%d",
		__get_str(zonename),
		__entry->nr_hpage,
		__entry->nr_hpage_nonzero,
		__entry->zone_free_hpages)
);

TRACE_EVENT(hpp_alloc_pages_gfp,

	TP_PROTO(struct page *page,
		gfp_t gfp,
		int highest_zoneidx,
		int nr_hpage,
		int nr_hpage_nonzero),

	TP_ARGS(page, gfp, highest_zoneidx, nr_hpage, nr_hpage_nonzero),

	TP_STRUCT__entry(
		__field(unsigned long, pfn)
		__field(unsigned long, gfp_flags)
		__string(highest_zonename, contig_page_data.node_zones[highest_zoneidx].name)
		__string(pg_zonename, zone_name_from_page(page))
		__field(int, migratetype)
		__field(int, nr_hpage)
		__field(int, nr_hpage_nonzero)
	),

	TP_fast_assign(
		__entry->pfn = page ? page_to_pfn(page) : -1UL;
		__entry->gfp_flags = (__force unsigned long)gfp;
		__assign_str(highest_zonename);
		__assign_str(pg_zonename);
		__entry->migratetype = page ? get_pageblock_migratetype(page) : 0;
		__entry->nr_hpage = nr_hpage;
		__entry->nr_hpage_nonzero = nr_hpage_nonzero;
	),

	TP_printk("page=%pK pfn=%lx req_zone=%s pg_zone=%s migratetype=%d nr_hugepages=%d nr_hugepages_nonzero=%d gfp=%s",
		__entry->pfn == -1UL ? NULL : pfn_to_page(__entry->pfn),
		__entry->pfn == -1UL ? 0 : __entry->pfn,
		__get_str(highest_zonename),
		__get_str(pg_zonename),
		__entry->migratetype,
		__entry->nr_hpage,
		__entry->nr_hpage_nonzero,
		show_gfp_flags(__entry->gfp_flags))
);

TRACE_EVENT(hpp_intercepted_hfree,

	TP_PROTO(struct page *page, int nr_hpage, int nr_hpage_nonzero),

	TP_ARGS(page, nr_hpage, nr_hpage_nonzero),

	TP_STRUCT__entry(
		__field(unsigned long, pfn)
		__string(pg_zonename, zone_name_from_page(page))
		__field(int, migratetype)
		__field(int, nr_hpage)
		__field(int, nr_hpage_nonzero)
	),

	TP_fast_assign(
		__entry->pfn = page ? page_to_pfn(page) : -1UL;
		__assign_str(pg_zonename);
		__entry->migratetype = page ? get_pageblock_migratetype(page) : 0;
		__entry->nr_hpage = nr_hpage;
		__entry->nr_hpage_nonzero = nr_hpage_nonzero;
	),

	TP_printk("page=%pK pfn=%lx pg_zone=%s migratetype=%d nr_hugepages=%d nr_hugepages_nonzero=%d",
		__entry->pfn == -1UL ? NULL : pfn_to_page(__entry->pfn),
		__entry->pfn == -1UL ? 0 : __entry->pfn,
		__get_str(pg_zonename),
		__entry->migratetype,
		__entry->nr_hpage,
		__entry->nr_hpage_nonzero)
);

TRACE_EVENT(hpp_insert_from_hfree,

	TP_PROTO(struct page *page, int nr_hpage, int nr_hpage_nonzero),

	TP_ARGS(page, nr_hpage, nr_hpage_nonzero),

	TP_STRUCT__entry(
		__field(unsigned long, pfn)
		__string(pg_zonename, zone_name_from_page(page))
		__field(int, migratetype)
		__field(int, nr_hpage)
		__field(int, nr_hpage_nonzero)
		__field(int, zone_free_hpages)
	),

	TP_fast_assign(
		__entry->pfn = page ? page_to_pfn(page) : -1UL;
		__entry->migratetype = page ? get_pageblock_migratetype(page) : 0;
		__entry->nr_hpage = nr_hpage;
		__entry->nr_hpage_nonzero = nr_hpage_nonzero;
		__assign_str(pg_zonename);
	),

	TP_printk("page=%pK pfn=%lx pg_zone=%s migratetype=%d nr_hugepages=%d nr_hugepages_nonzero=%d",
		__entry->pfn == -1UL ? NULL : pfn_to_page(__entry->pfn),
		__entry->pfn == -1UL ? 0 : __entry->pfn,
		__get_str(pg_zonename),
		__entry->migratetype,
		__entry->nr_hpage,
		__entry->nr_hpage_nonzero)
);

#endif /* _TRACE_HPP_H */
#include <trace/define_trace.h>
