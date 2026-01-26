#ifndef __heap_hpp_defined
#define __heap_hpp_defined
#pragma once


#include "large_heap.h"


namespace heap
{
	enum Cacheline {
		/** Take no special considerations for cacheline boundaries. */
		relaxed_cacheline,
		/** Smaller objects are ensured to not cross chacheline boundaries. Objects larger than a cachline start on a cacheline boundary. */
		contain_to_cacheline
	};
	enum Resize {
		do_not_move,
		may_move
	};

	template<class T, class ...Args>
	static T * new_obj_explicit(Cacheline strategy, Args&&... args);

	template<class T, class ...Args>
	static T * new_obj(Args&&... args);

	template<class T>
	static T * new_array(u32 count);

	template<class T>
	static T * resize_array(
		T * array,
		u32 size,
		u32 start = 0,
		Resize strategy = may_move);

	namespace raw
	{
		static void * malloc_obj(
			u32 size,
			u32 alignment,
			Cacheline strategy);

		/** Frees an object. Does not call the destructor.
		@param[in] obj:
			The object to free.
		@param[in] size:
			The */
		void free_obj(
			void * obj,
			u32 size = 0); /// The size of the object. Passing the size improves the efficiency of the operation, but is optional.

		void * malloc_region(
			u32 size,
			u32 alignment,
			defrag_fn_t defragmenter = nullptr,
			void * userdata = nullptr);

		void * resize_region(
			void * region, // The region to be resized.
			u32 new_start, // how many bytes to drop at the start of the region.
			u32 new_size, // how large the region should be, in bytes.
			u32 alignment, // Minimum alignment of the new region.
			Resize strategy = may_move); // Whether the region may be moved around.

		extern "C" {
			void free_region(void const * region);
		}

		template<class T>
		/** Allocates an object of type `T`.
		@param[in] strategy:
			How to treat cacheline boundaries. */
		static T * malloc_obj(Cacheline strategy = contain_to_cacheline);

		template<class T>
		static T * malloc_array(u32 count);
	}
}

#include "heap.inl"

#endif