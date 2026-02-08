#include "regions.h"
#include <env.h>

static inline int bucket_full(struct RegionBucket const * b) {
	return b->size == REGION_BUCKET_ENTRIES;
}

// Find a hole that fits the required size and alignment, return it, and delete it.
struct RegionEntry * find_hole(
	struct Regions * const this,
	u32 required_size,
	u32 alignment
)
{
#if DEBUG
	if(alignment & (alignment-1))
		panic("find_and_delete_hole: non-power-of-2 alignment requested");

#endif

	--alignment; // we need alignment-1 as a bitmask for later.

	for(struct RegionBucket * b = this->first_bucket; b; b = b->next)
	{
		if(!b->size)
			continue;

		struct RegionEntry * end = &b->values[b->start + b->size];

		for(struct RegionEntry * it = &b->values[b->start]; it != end; it++)
		{
#if DEBUG
/*			if(it->region.used)
				panic("find_hole(): called on mixed regions");*/
#endif
			if(it->region.used)
				continue;
			if(it->region.size < required_size)
				continue;

			addr_t mem_end = it->region.address + it->region.size;
			addr_t start = (it->region.address + alignment) & ~alignment;
			if(start + required_size <= mem_end)
				return it;
		}
	}

	return NULL;
}

struct RegionEntry * regions_find_containing(
	struct Regions * const this,
	addr_t addr)
{
	for(struct RegionBucket * b = this->first_bucket; b; b = b->next)
	{
		if(!b->size)
			continue;

		struct RegionEntry * end = &b->values[b->start + b->size + 1];

		for(struct RegionEntry * it = &b->values[b->start]; it != end; it++)
		{
			if((addr_t) addr - it->region.address < it->region.size)
			{
				return it;
			}
		}
#if 0
		// TODO: this code assumes ordered region entries per bucket, but they are not ordered.
		if(end->region.address + end->region.size <= addr)
		{
			if(found)
				panic("VIOLATION");
			continue;
		}

		for(struct RegionEntry * it = &b->values[b->start]; it != end; it++)
		{
			if(it->region.address <= addr)
			{
#if DEBUG
				if(it->region.address + it->region.size >= addr)
					panic("invalid address: not in any memory region");
#endif
				return it;
			}
		}
#endif
	}
	return NULL;
}


void regions_delete(
	struct RegionEntry * entry)
{
	struct RegionBucket * b = region_bucket(entry);

	b->size--;
	struct RegionEntry * last = &b->values[b->start + b->size];

#if DEBUG
	struct RegionEntry * first =  &b->values[b->start];
	if(entry < first)
		panic("entry before first");
	if(entry > last)
	{
		logint("&bucket", (addr_t) b);
		logint("start", b->start);
		logint("size", b->size);
		logint("entry", (addr_t) entry);
		logint("last", (addr_t) last);
		panic("entry after last");
	}
	if(entry < first || entry > last) panic("entry out of bounds");
#endif

	// TODO: if we are in the first half of the bucket, moving earlier entries upwards is better, halving the movement cost.
	for(struct RegionEntry * it = entry; it != last; it++)
	{
#if DEBUG
		if(linked_region(linked_region(&it[1])) != &it[1])
			panic("");
#endif
		linked_region(&it[1])->link.index--;
		it[0] = it[1];
#if DEBUG
		if(linked_region(linked_region(&it[0])) != &it[0])
			panic("");
#endif
	}
}

struct RegionEntry * previous_region(
	struct RegionEntry * src)
{
	struct RegionEntryLink link = *region_link(src);
	struct RegionBucket * b = link.bucket;

	if(link.index != b->start)
		return &src[-1];

	do
		b = b->prev;
		while(b && !b->size);

	if(b)
		return &b->values[b->start + b->size - 1];

	return NULL;
}

struct RegionEntry * next_region(struct RegionEntry * src)
{
	struct RegionEntryLink link = *region_link(src);
	struct RegionBucket * b = link.bucket;

	if(link.index+1 != b->start + b->size)
		return &src[1];

	do
		b = b->next;
		while(b && !b->size);

	if(b)
		return &b->values[b->start];

	return NULL;
}

void assert_unlinked(struct RegionEntry * it);

struct RegionEntryLink * regions_try_insert_at(
	struct RegionEntryLink const location,
	struct Region const region)
{
	struct RegionBucket * const b = location.bucket;

	if(bucket_full(b))
		return NULL;

#if DEBUG
	if(location->index > b->start + b->size)
		panic("");
	if(location->index < b->start)
		panic("");
#endif

	struct RegionEntry * start = &b->values[b->start];

	struct RegionEntryLink link = {
		.bucket = b,
		.index = location.index
	};

	struct RegionEntry * elem = &b->values[link.index];

	b->size++;
	// Grow a hole.
	if(b->start)
	{
		b->start--;
		for(struct RegionEntry * it = start; it != elem; it++)
		{
#if DEBUG
			if(linked_region(linked_region(&it[0])) != &it[0])
				panic("");
#endif
			linked_region(&it[0])->link.index--;
			it[-1] = it[0];
#if DEBUG
			if(linked_region(linked_region(&it[-1])) != &it[-1])
				panic("");
#endif
		}
		--elem;
		link.index--;
	} else {
		for(struct RegionEntry * it = &start[b->size]; --it != elem;)
		{
#if DEBUG
			if(linked_region(linked_region(&it[-1])) != &it[-1])
				panic("");
#endif
			linked_region(&it[-1])->link.index++;
			it[0] = it[-1];
#if DEBUG
			if(linked_region(linked_region(&it[0])) != &it[0])
				panic("");
#endif
		}
	}


	// Insert the element.
	*elem = (struct RegionEntry) {
		.region = region,
		.link = link
	};
#if DEBUG
	assert_unlinked(elem);
#endif

	return &elem->link;
}

void print_linked(struct RegionEntry * it);

struct RegionEntryLink * regions_try_insert(
	struct Regions * this,
	struct Region const entry)
{
#if RELEASE
	panic("todo: binary search, index");
#endif

	// Find slot to insert into.
	for(struct RegionBucket * b = this->first_bucket; b; b = b->next)
	{
		struct RegionEntry * end = &b->values[b->start + b->size];
		struct RegionEntry * start = &b->values[b->start];
		const u32 start_i = b->start;
		// TODO: skip buckets that can be categorically excluded due to their sorted nature.
	for(u32 i = 0; &start[i] != end; i++)
		if(start[i].region.address > entry.address)
		{
			// found region to insert before.
			return regions_try_insert_at((struct RegionEntryLink){
				.bucket = b,
				.index = i + start_i
			}, entry);
		}
#if DEBUG
		else if(start->region.address == entry->address)
		{
			logint("insert.address", entry->address);
			logint("insert.size", entry->size);
			print_linked(start);
			panic("region with that address already exists!");
		}
#endif
		// TODO: check what happens if a bucket has a hole at the front, or spare capacity at the end, but we did not insert before.
			// NOTE: Ideally, we would try to cluster buckets so that they do not have overlapping regions / span minimal total regions so that finding the right bucket is easier.
		// TODO: bucket prefetching also.
	}

	// none found: insert at the end.
	struct RegionBucket * b = this->last_bucket;
	return regions_try_insert_at((struct RegionEntryLink) {
		.bucket = b,
		.index = b->start + b->size
	}, entry);
}