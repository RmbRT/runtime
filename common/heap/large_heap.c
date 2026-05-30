#include "large_heap.h"
#include "large_heap/regions.h"
#include "heap.h"

#include "../env.h"

struct LargeHeap {
	CACHELINED
	struct Regions full_layout;
	struct Regions holes;

	// Currently probably slow. Prefer secondary allocation methods. Does not have any protection for bookkeeping data, but the bookkeeping data is kept separate from the allocations.

	// TODO: categorise holes based on size and link them separately for better performance.
	// TODO: do we also need a separate tracking of allocations? Maybe for realloc iterations?
	// TODO: indexing for faster search? Should that be part of the Regions object or separate?

	addr_t start; // start of heap region. Why?
	addr_t end; // end of used heap region. Why? For Sbrk?
	u32 free; // free leftover at end of heap. Why?
};

static CACHELINED struct LargeHeap s_heap;


#define SBRK(type, count) (type *) sbrk(sizeof(type) * count, alignof(type))


void print_linked(struct RegionEntry * it)
{
	logint("&region           ", (addr_t) it);
	logint("region.bucket     ", (addr_t) region_bucket(it));
	logint("region.index      ", it - region_bucket(it)->values);
	logint("region.memory     ", it->region.address);
	logint("region.size       ", it->region.size);
	logint("region.used       ", it->region.used);
	logint("      .link.bucket", (addr_t) it->link.bucket);
	logint("           .index ", it->link.index);
	struct RegionEntry * linked = linked_region(it);
	logint("&linked           ", (addr_t) linked);
	logint("linked.bucket     ", (addr_t) region_bucket(linked));
	logint("linked.index      ", linked - region_bucket(linked)->values);
	logint("linked.memory     ", linked->region.address);
	logint("linked.size       ", linked->region.size);
	logint("linked.used       ", linked->region.used);
	logint("      .link.bucket", (addr_t) linked->link.bucket);
	logint("           .index ", linked->link.index);
}


#if DEBUG
void assert_unlinked(struct RegionEntry * it)
{
	if(linked_region(it) != it)
	{
		print_linked(it);
		panic("region is linked to another region!");
	}
}

static inline void assert_linked(struct RegionEntry * it)
{
	if(linked_region(it) == it)
	{
		print_linked(it);
		panic("region is linked to itself!");
	}
}
#endif

static void init_heap();

static struct RegionBucket * add_bucket_after(
	struct Regions * this,
	struct RegionBucket * bucket);

static void split_bucket_at(
	struct RegionBucket * old_bucket,
	struct RegionBucket * new_bucket,
	u32 index)
{
#if DEBUG
	if(new_bucket->size != 0)
		panic("new_bucket must be empty");
	if(index < old_bucket->start)
		panic("index before start");
	if(index > old_bucket->start + old_bucket->size)
		panic("index after end");
#endif

	struct RegionEntry * src = &old_bucket->values[index];
	struct RegionEntry * dst = &new_bucket->values[0];
	const u32 count = old_bucket->size - index;
	for(u32 i = 0; i < count; i++)
	{
		dst[i] = src[i];
		linked_region(&dst[i])->link = (struct RegionEntryLink) {
			.bucket = new_bucket,
			.index = i
		};
	}

	new_bucket->start = 0;
	new_bucket->size = count;
	old_bucket->size -= count;

#if DEBUG
	if(old_bucket->start + old_bucket->size != index)
		panic("sanity check failed");
#endif
}

static struct RegionEntry * split_and_insert_at(
	struct Regions * this,
	struct RegionEntryLink const where,
	struct Region const region)
{
	struct RegionEntry e = {
		.region = region,
		.link = where
	};

	struct RegionBucket * extension = add_bucket_after(this, e.link.bucket);
	struct RegionEntry * dst;
	if(e.link.index == REGION_BUCKET_ENTRIES)
	{
		extension->size = 1;
		dst = &extension->values[0];
		dst->region = e.region;
		dst->link.bucket = extension;
		dst->link.index = 0;
	} else {
		split_bucket_at(e.link.bucket, extension, e.link.index);
		dst = &e.link.bucket->values[e.link.bucket->start + e.link.bucket->size++];
		*dst = e;
	}
	return dst;
}

static struct RegionEntry * split_and_insert(
	struct Regions * this,
	struct Region const region)
{
	return split_and_insert_at(
		this,
		(struct RegionEntryLink) {
			.bucket = this->last_bucket,
			.index = this->last_bucket->start + this->last_bucket->size
		},
		region);
}

static struct RegionEntryLink * do_insert(
	struct Regions * this,
	struct Region const region)
{
	{
		struct RegionEntryLink * insertion = regions_try_insert(this, region);
		if(insertion)
		{
#if DEBUG
			assert_unlinked(&insertion->bucket->values[insertion->index]);
#endif
			return &insertion->bucket->values[insertion->index].link;
		}
	}

	struct RegionEntry * allocated = split_and_insert(this, region);
#if DEBUG
	assert_unlinked(allocated);
#endif
	return &allocated->link;
}

static struct RegionEntryLink * do_insert_at(
	struct Regions * this,
	struct Region const region,
	struct RegionEntryLink const location)
{
	struct RegionEntryLink * link = regions_try_insert_at(location, region);
	if(link)
	{
#if DEBUG
		assert_unlinked(&link->bucket->values[link->index]);
#endif
		return link;
	}

	struct RegionEntry * allocated = split_and_insert_at(this, location, region);
#if DEBUG
	assert_unlinked(allocated);
#endif
	return &allocated->link;
}

static struct RegionBucket * add_bucket_after(
	struct Regions * this,
	struct RegionBucket * bucket)
{
	// TODO: add global list of unused buckets to s_heap that can be used to avoid overly eager SBRKs.
	struct RegionBucket * new_bucket = SBRK(struct RegionBucket, 1);
	struct RegionBucket * old_bucket = bucket;
	struct Region const new_bucket_region = {
		.address = (addr_t) new_bucket,
		.size = sizeof(struct RegionBucket),
		.used = 1,
	};
	new_bucket->start = 0;
	new_bucket->size = 0;

	new_bucket->next = old_bucket->next;
	new_bucket->prev = old_bucket;
	old_bucket->next = new_bucket;

	if(this->last_bucket == old_bucket)
		this->last_bucket = new_bucket;

	// Insert the allocated heap into the global memory map, so that it can benefit from defragmentation etc.
	struct RegionEntryLink * location;
	if(!(location = regions_try_insert(&s_heap.full_layout, new_bucket_region)))
		split_and_insert(&s_heap.full_layout, new_bucket_region);

	return new_bucket;
}

void * malloc_region(
	u32 size,
	u32 alignment,
	defrag_fn_t defragmenter,
	void * userdata)
{
	(void) defragmenter; (void) userdata;

	if(!s_heap.full_layout.last_bucket)
		init_heap();

#if DEBUG
	if(!size) panic("malloc_region: 0-sized region requested");
#endif

	struct RegionEntry * found;
	// TODO: switch to lookup in the hole table instead of full_layout.
	if((found = find_hole(&s_heap.holes, size, alignment)))
	{
		// Get the full_layout linked entry.
		struct RegionEntry * live_hole = linked_region(found);
		struct RegionEntryLink hole_link = found->link;

#if DEBUG
		assert_linked(found);
		assert_linked(live_hole);
		if(linked_region(live_hole) != found) panic("inconsistent");
		if(found == live_hole) panic("identical");
#endif

		struct RegionEntry hole = *live_hole;
		addr_t const hole_end = hole.region.address + hole.region.size;

		// Edit the live hole to be aligned etc.
		live_hole->region = (struct Region) {
			.address = (hole.region.address + (alignment-1)) & ~(alignment-1),
			.size = size,
			.used = 1,
		};

		void * result = (void *) live_hole->region.address;
		addr_t const alloc_end = live_hole->region.address + live_hole->region.size;


		regions_delete(found);
		live_hole->link = hole_link;
#if DEBUG
		assert_unlinked(live_hole);
/*
		logint("malloc().start", live_hole->region.address);
		logint("        .end  ", live_hole->region.address + live_hole->region.size);
		logint("        .size ", live_hole->region.size);
*/
#endif

		if(hole_end == alloc_end)
			return result;

		struct Region const next_hole = {
			.address = alloc_end,
			.size = hole_end - alloc_end,
			.used = 0,
		};

		struct RegionEntryLink * next_hole_full_link =
			do_insert_at(&s_heap.full_layout,
				next_hole,
				(struct RegionEntryLink){
					.bucket = hole_link.bucket,
					.index = hole_link.index+1
				});

		struct RegionEntryLink * next_hole_holes_link =
			do_insert(&s_heap.holes, next_hole);
		struct RegionEntryLink temp = *next_hole_full_link;
		*next_hole_full_link = *next_hole_holes_link;
		*next_hole_holes_link = temp;

#if DEBUG
/*
		logint("    hole.start", next_hole.address);
		logint("    hole.end  ", next_hole.address + next_hole.size);
		logint("    hole.size ", next_hole.size);
*/
#endif
		// TODO: linked_region() to get to global view (only once we switch to dual views).

		return result;
	} else
	{
		struct RegionBucket * lastBucket = s_heap.full_layout.last_bucket;
		struct RegionEntry * last = previous_region(
			&lastBucket->values[lastBucket->start + lastBucket->size]);
		if(last) {
		}

		// Allocate a new region.
		struct Region const r = {
			.address = (addr_t) sbrk(size, alignment),
			.size = size,
			.used = 1
		};
#if DEBUG
/*
		logint("malloc().start", r.address);
		logint("        .end  ", r.address + r.size);
		logint("        .size ", r.size);
*/
#endif
		do_insert(&s_heap.full_layout, r);

		return (void *) r.address;
	}
}

void free_region(void const * addr)
{
#if RELEASE
	panic("todo: add binary search, index");
#endif

	for(struct RegionBucket * b = s_heap.full_layout.first_bucket; b; b = b->next)
	{
		if(!b->size) continue;
		struct RegionEntry * end = &b->values[b->start + b->size - 1];
		if(end->region.address + end->region.size < (addr_t) addr)
			continue;

		struct RegionEntry * start = &b->values[b->start];
	for(u32 i = 0; i < b->size; i++)
	{
		struct RegionEntry * it = &start[i];
		if((addr_t) addr - it->region.address < it->region.size)
		{
#if DEBUG
			if(!it->region.used)
				panic("double free?");
			assert_unlinked(it);
#endif
			it->region.used = 0;

			struct RegionEntry * merged = it;

			// Merge with adjacent holes
			struct RegionEntry * next = next_region(it);
			if(next && !next->region.used)
			{
				addr_t end = next->region.address + next->region.size;
				merged->region.size = end - merged->region.address;
				struct RegionEntry * linked = linked_region(next);
#if DEBUG
				assert_linked(next);
#endif
				regions_delete(linked);
				regions_delete(next);
			}

#if DEBUG
			assert_unlinked(it);
#endif

			struct RegionEntry * prev = previous_region(it);
			if(prev && !prev->region.used)
			{
				addr_t end = it->region.address + it->region.size;
				prev->region.size = end - prev->region.address;
				struct RegionEntry * linked = linked_region(prev);
				struct RegionEntryLink prevloc = linked->link;
#if DEBUG
				assert_linked(prev);
#endif
				regions_delete(linked);
				regions_delete(it);
				prev->link = prevloc;
				it = prev;
				merged = prev;
			}
#if DEBUG
			if(it != merged) panic("");
			assert_unlinked(it);
#endif

			struct RegionEntryLink * insert =
				do_insert(&s_heap.holes, merged->region);

#if DEBUG
			assert_unlinked(merged);
#endif
			struct RegionEntryLink hole_link = *insert;
			*insert = merged->link;
			merged->link = hole_link;

#if DEBUG
			if(&linked_region(merged)->link != insert) panic("");
			assert_linked(merged);
			assert_linked(linked_region(merged));
#endif
			return;
		}
	}
	}
	panic("could not find an allocation for pointer");
}

void * resize_or_alloc_region(
	void * region,
	u32 new_size,
	u32 alignment,
	i32 new_start,
	region_relocation_fn_t relocator)
{
	if(!region) return malloc_region(new_size, alignment, NULL, NULL);
	return resize_region(region, new_size, alignment, new_start, relocator);
}

void * resize_region(
	void * region,
	u32 new_size,
	u32 alignment,
	i32 new_start,
	region_relocation_fn_t relocator)
{
	if(!region)
		panic("resize(NULL)");
	addr_t old_region;
	unsigned old_size;
	{
		struct RegionEntry const * found = regions_find_containing(
			&s_heap.full_layout,
			(addr_t) region);

		if(!found)
		{
			logint("region.addr", (addr_t)region);
			logint("      .new_size", new_size);
			logint("      .alignment", alignment);
			logint("      .new_start", new_start);
			panic("region not found");
		}

		if(!found->region.used)
			panic("double free?");

		if(found->region.address != (addr_t)region)
		{
			logint("requested region", (addr_t)region);
			logint("returned region", (addr_t)found->region.address);
			logint("returned region size", (addr_t)found->region.size);
			panic("error in find logic");
		}

		old_region = found->region.address;
		old_size = found->region.size;
	}

	unsigned cut_bytes = new_start >= 0 ? new_start : 0;
	unsigned added_bytes = new_start < 0 ? -new_start : 0;
	if(added_bytes > new_size)
		added_bytes = new_size;

	// TODO: attempt in-place resizing (looking at surrounding holes) which would not require data relocation.

	// TODO: Free the region first, then allocate new, then call relocator. This way, we have less problems with fragmentation. The new buffer might overlap the old buffer, and the relocator either only has read-only access, or only address-only access to adjust the moved data (we basically want a memmove() here).
		// TODO: ensure that allocating the new buffer does not corrupt the contents of the old buffer (the heap must not modify any memory that is not already owned by bookkeeping during this operation). If this does not work, we need a combined version of both, or something. For now, we could simply modify some global mutex that forbids touching new memory or something.

	// allocate a new region and relocate the old memory.
	free_region((void *)old_region);
	void * new_region = malloc_region(new_size, alignment, NULL, NULL);
	unsigned relocate_size = old_size > cut_bytes ? old_size - cut_bytes : 0;
	// TODO: this needs more thorough re-checking. But at least for when we do not use the start parameter, then it works.
	if(relocate_size + added_bytes > new_size)
		relocate_size = new_size - added_bytes;
/*
	logint("resize.old", old_region);
	logint("      .old_size", old_size);
	logint("      .new", (addr_t)new_region);
	logint("      .new_size", new_size);
	logint("      .relocate", relocate_size);*/

	if(relocate_size)
	{
		if(relocator != NULL)
			relocator(
				(void *)((addr_t)new_region + added_bytes),
				(void const *)(old_region + cut_bytes),
				relocate_size);
		else
			memmove(
				(void *)((addr_t)new_region + added_bytes),
				(void const *)(old_region + cut_bytes),
				relocate_size);
	}

	return new_region;
}

static void init_heap() {
	struct RegionBucket * bucket = SBRK(struct RegionBucket, 1);
	s_heap.full_layout.first_bucket = bucket;
	s_heap.full_layout.last_bucket = bucket;

	bucket->prev = NULL;
	bucket->next = NULL;

	bucket->start = 0;
	bucket->size = 1;
	bucket->values[0] = (struct RegionEntry) {
		.region = {
			.address = (addr_t) bucket,
			.size = sizeof(struct RegionBucket),
			.used = 1
		},
		.link = {
			.bucket = bucket,
			.index = 0
		}
	};

	struct RegionBucket * holes_bucket = malloc_region(
		sizeof(struct RegionBucket),
		alignof(struct RegionBucket),
		NULL,
		NULL);
	s_heap.holes.first_bucket = holes_bucket;
	s_heap.holes.last_bucket = holes_bucket;

	holes_bucket->prev = NULL;
	holes_bucket->next = NULL;
	bucket->start = 0;
	bucket->size = 0;
}