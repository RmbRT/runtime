#ifndef __heap_h_defined
#define __heap_h_defined
#pragma once


#include "large_heap.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Allocates a small object on a heap that is guaranteed to be fragmentation-free.
	This function should be used for new/delete of singular objects. This should never be called with dynamic sizes. It will panic if called with large sizes.

@param[in] size:
	The size of the object in bytes.
@param[in] alignment:
	A power of 2, indicating the required alignment. Must be 16 at most.
@param[in] contain_to_cacheline:
	If true, the object will not cross a cacheline (if it is less than a cacheline in size). If the object is larger than a cacheline, this simply aligns it to a cacheline.
@return
	The address of the allocated object. */
void * malloc_obj(
	u32 size,
	u32 alignment,
	u8 contain_to_cacheline);
/** Frees a small object allocated via malloc_obj.
	Internally calls get_obj_arena and free_obj_in_arena. */
void free_obj(void const * obj, u32 size, u32 alignment);

/** Retrieves the fitting arena for a specified set of allocation constraints.
@return
	The arena that best fits the desired object size and alignment. */
struct ObjArena * get_obj_arena(u32 size, u32 alignment);
/** Allocates an object in an arena. */
void * malloc_obj_in_arena(
	struct ObjArena *,
	u8 contain_to_cacheline);
/** Frees an object that was allocated in the specified arena.
	Panics if the object is not in the arena. */
void free_obj_in_arena(
	struct ObjArena *,
	void const * obj);

/** Allocates a variably sized region on a fragmenting heap.
	This function should be used for variably-sized allocations. This heap is prone to fragmentation over time, so it allows each allocation to register a defragmentation routine which allows the region to be moved around in memory when heap defragmentation is requested.
@param[in] size:
	The size of the memory region in bytes.
@param[in] alignment:
	A power of 2, indicating the required alignment.
@param[in] defragmenter:
	A defragmentation handler. See defrag_fn_t. If NULL, the allocated memory will not be eligible for defragmentation.
@param[in] userdata:
	An optional pointer that will be passed to the defragmenter. */
void * malloc_region(
	u32 size,
	u32 alignment,
	defrag_fn_t defragmenter,
	void * userdata);

u32 region_size(void * region);

/** Resizes a region without relocating it.
@param[in] region:
	The region to resize.
@param[in] new_size:
	The new desired size in bytes.
@param[in] new_start:
	The bytes to add to or remove from the start of the region. Added bytes will be uninitialised. Adding bytes to the start of the region will not move it around.
@return
	On success, region + new_start. On failure, returns NULL. */
void * resize_region_in_place(
	void * region,
	u32 new_size,
	i32 new_start);

/** A callback function that can properly relocate data during a resizing operation. */
typedef void (*region_relocation_fn_t)(
	void * dst,
	void const * src,
	u32 size);

/** Same as resize_region, but accepts NULL, and will malloc then. */
void * resize_or_alloc_region(
	void * region,
	u32 new_size,
	u32 alignment,
	i32 new_start,
	region_relocation_fn_t relocator);

/** Resizes a region, potentially relocating it.
@param[in] region:
	The region to resize.
@param[in] new_size:
	The new desired size in bytes.
@param[in] alignment:
	The required alignment of the region.
@param[in] new_start:
	The bytes to add to or remove from the start of the region. Added bytes will be uninitialised.
@param[in] relocator:
	A function that gracefully migrates the data between the old and new regions. It is called during relocation and has access to both the old and the new regions. It is only called if the region is actually relocated. The old and new regions may overlap. If NULL is passed, data is treated as bytes and moved automatically.
@return
	The new starting address of the region. Traps on failure. */
void * resize_region(
	void * region,
	u32 new_size,
	u32 alignment,
	i32 new_start,
	region_relocation_fn_t relocator);

// TODO: we probably want to add alignment and size as parameters for more efficient freeing.
void free_region(void const *);



/** Allocates temporary memory.
	This is a very fast allocator that places all allocation requests in mostly contiguous memory, leading to cache-friendly access patterns. It is very fast, but does not support individual free() operations. If not enough memory is available, allocates more memory (see prepare_temp()). */
void * malloc_temp(u32 size, u32 alignment);
/** Deallocates all temporary memory.
	Deallocates all temporary memory allocated via malloc_temp() since the last call to free_temp(). This actually frees the entire memory pool that was held by the temporary allocator. */
void free_temp();

/** The current total usage of temporary memory.
	This function can be used to optimally configure the temporary memory allocator based on its previous use.
@return
	The current total usage of temporary memory, in bytes. */
u32 temp_memory_usage();

/** Configures the temporary memory allocator.
	Use this together with temp_memory_usage() to optimise the allocator based on previous workloads.
@param[in] init_size:
	The initial memory pool the allocator should have. If the allocator is already in use (i.e., malloc_temp() has already been called since the last call to free_temp()), this parameter will only have an effect after free_temp() is called. Only every first call to malloc_temp() will use this parameter.
@param[in] min_grow_size:
	When the allocator runs out of memory, by at least how much to grow the memory pool. This immediately affects the next and all following attempts to grow the memory pool, even if free_temp() is not called. */
void prepare_temp_alloc(u32 init_size, u32 min_grow_size);

#ifdef __cplusplus
}
#endif

#endif