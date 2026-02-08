#ifndef __heap_large_heap_holes_table_h_defined
#define __heap_large_heap_holes_table_h_defined
#pragma once

#include "../heap_common.h"

#ifdef __cplusplus
extern "C" {
#endif

struct RegionBucket;
struct RegionEntryLink {
	struct RegionBucket * bucket;
	u16 index;
};
struct RegionEntryLinkInsertion
{
	bool happened;
	struct RegionEntryLink insertion;
};

struct Region {
	addr_t address;
	u32 size: 31;
	u8 used: 1;
};
struct RegionEntry {
	struct Region region;
	struct RegionEntryLink link; // sneed it or feed it?
};


#define REGION_BUCKET_ENTRIES 256
struct RegionBucket {
	CACHELINED
	u16 start;
	u16 size;
	struct RegionBucket * prev; // TODO: check whether it can be removed.
	struct RegionBucket * next;
	// TODO: maybe add a min/max address field for faster filtering without touching the values array, or add a secondary accelerator structure that allows for faster filter traversal.

	// Sorted array of regions for faster lookup.
	struct RegionEntry values[REGION_BUCKET_ENTRIES];
};

struct Regions {
	struct RegionBucket * first_bucket;
	struct RegionBucket * last_bucket;
};


void regions_delete(struct RegionEntry * entry);
struct RegionEntry * find_hole(
	struct Regions *,
	u32 size,
	u32 alignment);

struct RegionEntry * regions_find_containing(
	struct Regions * const this,
	addr_t addr);

struct RegionEntryLink * regions_try_insert(
	struct Regions *,
	struct Region const entry);

struct RegionEntryLink * regions_try_insert_at(
	struct RegionEntryLink const location,
	struct Region const region);

// currently a no-op.
static inline struct
RegionEntry * linked_region(
	struct RegionEntry const *src
) { return &src->link.bucket->values[src->link.index]; }

static inline struct
RegionBucket * region_bucket(
	struct RegionEntry const * src) { return linked_region(src)->link.bucket; }
static inline struct
RegionEntryLink const * region_link(
	struct RegionEntry const * src) { return &linked_region(src)->link; }

struct RegionEntry * previous_region(struct RegionEntry *);
struct RegionEntry * next_region(struct RegionEntry *);

#ifdef __cplusplus
}
#endif

#endif