#ifndef __xyz_string_h_defined
#define __xyz_string_h_defined
#pragma once

#pragma pack(push, 1)

struct String
{
	char * ptr;
	u32 length;
};

#define String(x) (struct String){ x, sizeof(x)-1 }
#define StringNULL (struct String){ NULL, 0 }

struct Slice {
	void * ptr;
	u32 count;
};


struct BigSlice {
	void * ptr;
	u64 count;
};

#pragma pack(pop)


static_assert(sizeof(struct Slice) == sizeof(void*) + sizeof(u32));
static_assert(sizeof(struct BigSlice) == sizeof(void*) + sizeof(u64));

#endif