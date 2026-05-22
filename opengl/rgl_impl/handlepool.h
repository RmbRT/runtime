#include <env.h>
#include <heap/heap.h>

struct HandlePool {
	u32 size, alignment;
	u64 used;
	void * handles[64];
};
#define HP_INIT(type) { .size = sizeof(type), .alignment = alignof(type) }
static void handle_pool_alloc(
	struct HandlePool * this, u32 count, void * handles[])
{
	u8 used = _PopcountU64(this->used);
	u8 free = 64 - used;
	if(count > free) panic("Ran out of handles");
	for(u32 i = 0; i < count; i++)
	{
		void * obj = malloc_region(this->size, this->alignment, NULL, NULL);
		memset(obj, 0, this->size);
		handles[i] = obj;
		this->handles[i] = obj;
	}
}