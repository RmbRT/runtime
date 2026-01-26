#include <wasm_simd128.h>

#include "../env.h"
#include "heap.h"

#ifdef DEBUG_HEAP
#define DEBUG DEBUG_HEAP
#endif


/*	3 types of heaps:
		tiny object heap (individual slots, optimised, is this even good? Should be separately exposed)
			this is actually retarded. Anyone who allocates a few bytes dynamically...
		small object heap (individual slots, evenly sized, resistant to fragmentation)
			Different size categories allow for easy slot-based allocation.
			This is what normal new should be doing, probably. Although OOP style objects are retarded.
		large / variable object heap (uneven size, can fragment, maybe add defrag support?)
			This is what all array allocations should be doing? */
