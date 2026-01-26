#ifndef __heap_large_heap_h_defined
#define __heap_large_heap_h_defined
#pragma once

#include "heap_common.h"


#ifdef __cplusplus
extern "C" {
#endif

struct DefragRequest;
struct DefragResponse;
typedef void (*defrag_fn_t)(struct DefragRequest const *, struct DefragResponse *);
/*
struct LargeHeapEntryCold {
	u16 offset; // user pointer offset? Probably required for defrag requests?
	defrag_fn_t defragmenter; //
	void * userdata;
};*/

struct DefragRequest {
	void * memory; /// The memory area.
	u32 bytes; /// The size of our memory area.
	void * userdata; /// Associated data specified by the user.
};

struct DefragResponse {
	u8 moved;
};


#ifdef __cplusplus
}
#endif

#endif