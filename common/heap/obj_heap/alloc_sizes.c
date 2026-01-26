#include "../heap_common.h"
#include <env.h>
#include "../heap.h"

struct ObjArenaDesc {
	u16 slot_size;
	u16 slot_alignment;
};

/** These are the available allocation sizes and their alignments.
	These are part of the medium-sized allocator and are efficient to look up, as they are slot-based. Larger allocations than these are in a separate allocator. */
static CACHELINED const struct ObjArenaDesc s_obj_arena_types[] = {
	{    8,    8 },
	{   12,    4 },
	{   16,   16 },
	{   20,    4 },
	{   24,    8 },
	{   28,    4 },
	{   32,   32 },
	{   48,   16 },
	{   64,   64 },
	{   80,   16 },
	{   96,   16 },
	{  128,  128 },
	{  176,   16 },
	{  256,  256 }
};
static_assert(sizeof(s_obj_arena_types) <= CACHELINE);

#define countof(x) (sizeof(x) / sizeof(*(x)))

#define BUCKET_SIZE 1024

struct BucketBlooms
{
	u32 * t1;
	u32 (* t2)[32];
};
struct ArenaBuckets
{
	void ** memory;
	struct BucketBlooms blooms_available;
	u32 elems_allocated;
};


struct ObjArena {
	struct ObjArenaDesc desc;
	u32 bucket_count;
	struct ArenaBuckets buckets;
};
static CACHELINED struct ObjArena s_obj_arenas[countof(s_obj_arena_types)];

struct ObjArena * get_obj_arena(
	u32 size,
	u32 alignment)
{
	for(unsigned arena = 0; arena < countof(s_obj_arena_types); arena++)
	{
		struct ObjArenaDesc const * d = &s_obj_arena_types[arena];
		if(d->slot_size >= size
		&& d->slot_alignment >= alignment)
		{
			struct ObjArena * a = &s_obj_arenas[arena];
			a->desc = *d;
			return a;
		}
	}

	panic("Requested unsupported object arena.");
}


static inline unsigned bloom_find_1(u32 bloom)
{
	unsigned i = 0;
	i |= !(bloom &  0x0000ffff) * 16;
	i |= !(bloom & (0x000000ff << i)) * 8;
	i |= !(bloom & (0x0000000f << i)) * 4;
	i |= !(bloom & (0x00000003 << i)) * 2;
	i |= !(bloom & (0x00000001 << i)) * 1;

	return i;
}

void * malloc_obj_in_arena(
	struct ObjArena * arena,
	u8 contain_to_cacheline)
{
	(void) contain_to_cacheline;

	for(unsigned b = arena->bucket_count; b--;)
	{
		u32 * t1 = &arena->buckets.blooms_available.t1[b];
		if(*t1)
		{
			unsigned i = bloom_find_1(*t1);

			u32 * t2 =  &arena->buckets.blooms_available.t2[b][i];
			unsigned j = bloom_find_1(*t2);

			*t2 &= ~(1 << j);
			if(!*t2)
				*t1 &= ~(1 << i);

			arena->buckets.elems_allocated++;
			addr_t bucket = (addr_t) arena->buckets.memory[b];
			bucket += arena->desc.slot_size * (i * 32 + j);
			return (void *)bucket;
		}
	}

	if(!arena->bucket_count++)
	{
		arena->buckets.memory = malloc_region(
			sizeof(void *),
			alignof(void *),
			NULL, NULL);
		arena->buckets.blooms_available.t1 = malloc_region(
			sizeof(u32),
			alignof(u32),
			NULL, NULL);
		arena->buckets.blooms_available.t2 = malloc_region(
			sizeof(u32) * 32,
			64,
			NULL, NULL);
	} else {
		arena->buckets.memory = resize_region(
			arena->buckets.memory,
			sizeof(void *) * arena->bucket_count,
			alignof(void *),
			0,
			NULL);
		arena->buckets.blooms_available.t1 = resize_region(
			arena->buckets.blooms_available.t1,
			sizeof(u32) * arena->bucket_count,
			alignof(u32),
			0,
			NULL);
		arena->buckets.blooms_available.t2 = resize_region(
			arena->buckets.blooms_available.t2,
			(32 * sizeof(u32)) * arena->bucket_count,
			64,
			0,
			NULL);
	}

	arena->buckets.memory[arena->bucket_count-1] = malloc_region(
		arena->desc.slot_size * 1024,
		arena->desc.slot_alignment,
		NULL, NULL);

	arena->buckets.blooms_available.t1[arena->bucket_count - 1] = ~(u32)0;
	u32 * t2 = arena->buckets.blooms_available.t2[arena->bucket_count - 1];

	for(unsigned j = 0; j < 32; j++)
		t2[j] = ~(u32)0;
	t2[0] = ~(u32)1;
	arena->buckets.elems_allocated++;
	return arena->buckets.memory[arena->bucket_count-1];
}

void * malloc_obj(
	u32 size,
	u32 alignment,
	u8 contain_to_cacheline)
{
	return malloc_obj_in_arena(
		get_obj_arena(size, alignment),
		contain_to_cacheline);
}

void free_obj(
	void const * obj,
	u32 size,
	u32 alignment)
{
	struct ObjArena * arena = get_obj_arena(size, alignment);
	free_obj_in_arena(arena, obj);
}

void free_obj_in_arena(
	struct ObjArena * arena,
	void const * obj)
{
	u32 bucket_size = arena->desc.slot_size * 1024;

	for(unsigned i = 0; i < arena->bucket_count; i++)
		if(arena->buckets.memory[i] <= obj
		&& arena->buckets.memory[i] + bucket_size > obj)
		{
			unsigned slot = (obj - arena->buckets.memory[i]) / arena->desc.slot_size;
			if(arena->buckets.blooms_available.t2[i][slot / 32] & 1<<(slot&31))
				panic("double free");
			arena->buckets.blooms_available.t2[i][slot / 32] |= 1 << (slot & 31);
			arena->buckets.blooms_available.t1[i] |= 1 << (slot / 32);
			arena->buckets.elems_allocated--;
			return;
		}
	panic("Object not part of this arena.");
}