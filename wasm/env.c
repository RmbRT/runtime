#include "env.h"

// Fixed page size as per WASM spec.
#define PAGE_SIZE 0x10000u

typedef u32 addr_t;
typedef u32 size_t;

static inline unsigned current_pages()
	{ return __builtin_wasm_memory_size(0); }

IMPORT void log_int(char const * name, u16 size, int x);

void logint(char const * msg, int x)
{
	u16 i = 0;
	while(msg[i]) i++;
	log_int(msg, i, x);
}

IMPORT void invalidated_memory();

static inline void add_pages(u32 additional)
{
	__builtin_wasm_memory_grow(0, additional);
	invalidated_memory();
}

static u32 current_mem_size;
void * sbrk(u32 bytes, u32 alignment)
{
	if(current_mem_size == 0)
		current_mem_size = current_pages() * PAGE_SIZE;

	// logint("sbrk.size     ", bytes);
	// logint("    .alignment", alignment);

	u32 end = current_mem_size;
	if(end & (alignment-1))
	{
		bytes += alignment-1;
		end += alignment-1;
		end &= ~(alignment-1);
	}

	u32 spare = (PAGE_SIZE - (current_mem_size & (PAGE_SIZE-1))) & (PAGE_SIZE - 1);

	if(spare < bytes)
		add_pages((PAGE_SIZE-1 + bytes-spare) / PAGE_SIZE);
	current_mem_size += bytes;

	// logint("    .result   ", end);
	return (void *) end;
}


IMPORT void module_panicked(
	char const * msg, u16 m,
	char const * file, u16 f,
	unsigned line,
	char const * function, u16 fn);
_Noreturn void _panic(char const * msg, char const * file, unsigned line, char const * fun)
{
	u16 m = 0;
	while(msg[m]) m++;

	u16 f = 0;
	while(file[f]) f++;

	u16 fn = 0;
	while(fun[fn]) fn++;

	module_panicked(msg, m, file, f, line, fun, fn);
	__builtin_unreachable();
}

EXPORT void __wasm_on_timer(timer_fn_t handler, u32 v1, u32 v2)
{
	handler(v1, v2);
}

EXPORT void __wasm_on_input_event()
{
}