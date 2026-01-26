#include <range.h>

enum WriteFileResult
{
	WriteFileResult_OK
};

enum WriteFileResult OS_fs_WriteFile(
	struct String file,
	void const * data,
	unsigned size);

struct UserAlloc {
	void *(*alloc_fn) (u64 size, void * user_ptr);
	void * user_ptr;
};

enum ReadFileResult_TAG: u8 {
	ReadFileResult_OK,
	ReadFileResult_Other,
	ReadFileResult_NotFound,
	ReadFileResult_IsDirectory,
	ReadFileResult_InvalidPath,
	ReadFileResult_Forbidden,
	ReadFileResult_Memory,
	ReadFileResult_ReadError
};
#pragma pack(push, 1)
struct ReadFileResult {
	enum ReadFileResult_TAG tag;
	union {
		struct BigSlice ok;
	};
};
#pragma pack(pop)

struct ReadFileResult OS_fs_ReadFile(
	struct String file,
	struct UserAlloc * alloc);

// Request the user to provide a file.
void OS_fs_RequestFile(
	struct String description,
	struct String mime);