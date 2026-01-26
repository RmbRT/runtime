#include <fs.h>
#include <heap/heap.h>

IMPORT enum WriteFileResult __wasm_OS_fs_WriteFile(
	char const * file_name, u32 file_name_len,
	void const * data, u32 size);

enum WriteFileResult OS_fs_WriteFile(
	struct String file,
	void const * data, u32 size)
{
	return __wasm_OS_fs_WriteFile(file.ptr, file.length, data, size);
}

EXPORT void on_file_dropped();


static enum ReadFileResult_TAG __wasm_OS_fs_ReadFile(
	char const *, u32,
	void *(*)(u64, void *),
	void *,
	struct BigSlice *) { return ReadFileResult_Forbidden; }


static void * default_file_alloc(u64 size, void *)
{
	return malloc_region(size, CACHELINE, NULL, NULL);
}

struct ReadFileResult OS_fs_ReadFile(
	struct String file,
	struct UserAlloc * alloc)
{
	void * alloc_fn = alloc ? alloc->alloc_fn : default_file_alloc;
	void * user_ptr = alloc ? alloc->user_ptr : NULL;

	struct BigSlice data = { NULL, 0 };
	enum ReadFileResult_TAG tag = __wasm_OS_fs_ReadFile(
		file.ptr, file.length,
		alloc_fn,
		user_ptr,
		&data);
	return (struct ReadFileResult){
		.tag = tag,
		.ok = data
	};
}

EXPORT void * __wasm_vcall_allocator(
	void *(*alloc_fn) (u64 size, void * user_ptr),
	u64 size,
	void * user_ptr)
{
	return alloc_fn(size, user_ptr);
}


IMPORT void __wasm_OS_fs_RequestFile(
	char const *, u32,
	char const *, u32);

void OS_fs_RequestFile(
	struct String desc,
	struct String mime)
{
	__wasm_OS_fs_RequestFile(desc.ptr, desc.length, mime.ptr, mime.length);
}