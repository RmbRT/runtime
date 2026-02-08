#include <heap/heap.h>
#include <env.h>

static struct {
	CACHELINED
	void ** memories;
	u32 memories_count;
	addr_t last_alloc_end;
	u32 last_region_capacity;

	u32 total_size;

	u32 init_size;
	u32 min_grow_size;
} s_temp_heap = {
	.memories = NULL,
	.memories_count = 0,
	.last_alloc_end = 0,
	.last_region_capacity = 0,

	.total_size = 0,

	.init_size = 4096,
	.min_grow_size = 16 * 1024
};

static void temp_grow(u32 size, u32 alignment)
{
	if(!s_temp_heap.memories_count++) {
		s_temp_heap.memories = malloc_region(
			sizeof(void*),
			alignof(void*),
			NULL,
			NULL);
		s_temp_heap.last_region_capacity =
			(s_temp_heap.init_size > size)
				? s_temp_heap.init_size
				: size;
	} else {
		panic("todo: implement resize_region()");
		s_temp_heap.memories = resize_region(s_temp_heap.memories,
			sizeof(void*) * s_temp_heap.memories_count,
			alignof(void *),
			0,
			NULL);
		s_temp_heap.last_region_capacity =
			(s_temp_heap.min_grow_size > size)
				? s_temp_heap.min_grow_size
				: size;
	}

	void * new_region = malloc_region(
		s_temp_heap.last_region_capacity, alignment,
		NULL, NULL);

	s_temp_heap.last_alloc_end = (addr_t) new_region;
	s_temp_heap.memories[s_temp_heap.memories_count-1] = new_region;
}

void * malloc_temp_unaligned(u32 size)
{
	if(s_temp_heap.last_region_capacity < size)
		temp_grow(size, 1);

	addr_t old = s_temp_heap.last_alloc_end;
	addr_t end = old + size;
	s_temp_heap.last_alloc_end = end;
	s_temp_heap.last_region_capacity -= size;
	s_temp_heap.total_size += size;

	return (void *) old;
}

void * malloc_temp(u32 size, u32 alignment)
{
	u32 alignment_bits = alignment-1;
#if DEBUG
	if(alignment & alignment_bits)
		panic("non power-of-2 alignment");
#endif

	u32 misalignment = (s_temp_heap.last_alloc_end & alignment_bits);
	if(misalignment) misalignment = alignment - misalignment;

	// if we ran out of memory, add a new region.
	if(s_temp_heap.last_region_capacity < size + misalignment)
		temp_grow(size, alignment);

	// bump the allocator.
	addr_t old = s_temp_heap.last_alloc_end;
	addr_t next_aligned = (old + alignment_bits) & ~alignment_bits;
	addr_t end = next_aligned + size;
	s_temp_heap.last_alloc_end = end;
	s_temp_heap.last_region_capacity -= end - old;
	s_temp_heap.total_size += size;

	return (void *) next_aligned;
}

void free_temp()
{
	for(unsigned i = 0; i < s_temp_heap.memories_count; i++)
		free_region(s_temp_heap.memories[i]);
	if(s_temp_heap.memories_count)
		free_region(s_temp_heap.memories);
	s_temp_heap.memories = 0;
	s_temp_heap.memories_count = 0;
	s_temp_heap.last_region_capacity = 0;
	s_temp_heap.total_size = 0;
}

// Ideally, do something like:
// prepare_temp_alloc(temp_memory_usage() + 16Ki, max(temp_memory_usage() * 0.25, 16Ki))
// This makes sure the next frame has some spare capacity compared to this frame, but spikes only last for one more frame, and growth is fast enough. Assuming that relatively even usage patterns repeat across frames.
void prepare_temp_alloc(u32 init_size, u32 min_grow_size)
{
	s_temp_heap.init_size = init_size;
	s_temp_heap.min_grow_size = min_grow_size;
}

u32 temp_memory_usage() { return s_temp_heap.total_size; }