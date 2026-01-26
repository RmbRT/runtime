#include "heap.h"

namespace heap::raw
{
	template<class T>
	static inline T * malloc_obj(Cacheline strategy)
	{
		return (T *) ::malloc_obj(
			sizeof(T),
			alignof(T),
			strategy == contain_to_cacheline);
	}

	template<class T>
	static inline T * malloc_array(u32 count)
	{
		return (T *) ::malloc_region(
			sizeof(T) * count,
			alignof(T),
			nullptr,
			nullptr);
	}

	template<class T>
	static inline T * malloc_array_aligned(u32 count, u32 alignment)
	{
		return (T *) ::malloc_region(
			sizeof(T) * count,
			alignment,
			nullptr,
			nullptr);
	}

	template<class T>
	static inline void free_array(T * array)
	{
		return raw::free_region(array);
	}
}

namespace heap
{
	template<class T, class ...Args>
	static inline T * new_obj_explicit(Cacheline strategy, Args&&... args)
	{
		return new (raw::malloc_obj<T>(strategy)) T((Args&&)args...);
	}

	template<class T, class ...Args>
	static inline T * new_obj(Args&&... args)
	{
		return new_obj_explicit<T>(contain_to_cacheline, (Args&&)args...);
	}

	template<class T>
	static inline T * new_array(u32 size)
	{
		T * array = raw::malloc_array<T>(size);
		for(u32 i = 0; i < size; i++)
			new (&array[i]) T();
		return array;
	}

	// TODO: resize with split, so that large arrays can be partially moved or even split into chunks if necessary.
	template<class T>
	static inline T * resize_array(
		T * array,
		u32 size,
		u32 start,
		Resize strategy)
	{
		return raw::resize_region(
			array,
			sizeof(T) * size,
			sizeof(T) * start,
			alignof(T),
			strategy);
	}
}