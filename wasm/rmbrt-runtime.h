#ifndef __wasm_h_defined
#define __wasm_h_defined
#pragma once

#define RMBRT_RUNTIME_WASM 1

#ifndef IMPORT_MODULE_NAME
#define IMPORT_MODULE_NAME "env"
#endif

typedef signed char i8; typedef unsigned char u8;
typedef int i32; typedef unsigned int u32;
typedef short i16; typedef unsigned short u16;
typedef long long i64; typedef unsigned long long u64;

static_assert(sizeof(i64) == 8);
static_assert(sizeof(i32) == 4);
static_assert(sizeof(i16) == 2);
static_assert(sizeof(i8) == 1);
static_assert(sizeof(u64) == 8);
static_assert(sizeof(u32) == 4);
static_assert(sizeof(u16) == 2);
static_assert(sizeof(u8) == 1);
static_assert(sizeof(void *) == 4);

struct u8xy  { u8    x, y; };
struct i8xy  { i8    x, y; };
struct u16xy { u16   x, y; };
struct i16xy { i16   x, y; };
struct i32xy { i32   x, y; };
struct u32xy { u32   x, y; };
struct i64xy { i64   x, y; };
struct u64xy { u64   x, y; };
struct f32xy { float x, y; };


#define _PopcountU64 (u8)__builtin_popcountll
#define _PopcountU32 (u8)__builtin_popcountl

static inline i16 _AbsI16(i16 x) { return (x < 0) ? -x : x; }
static inline i32 _AbsI32(i32 x) { return (x < 0) ? -x : x; }
static inline i64 _AbsI64(i64 x) { return (x < 0) ? -x : x; }
static inline u16 _AbsU16(i16 x) { return (x < 0) ? -x : x; }
static inline u32 _AbsU32(i32 x) { return (x < 0) ? -x : x; }
static inline u64 _AbsU64(i64 x) { return (x < 0) ? -x : x; }
static inline u32 _MinU32(u32 x, u32 y) { return (x < y) ? x : y; }
static inline u32 _MaxU32(u32 x, u32 y) { return (x > y) ? x : y; }
static inline u8  _CtzU32(u32 x) { return __builtin_ctz(x); }
static inline u8  _ClzU32(u32 x) { return __builtin_clz(x); }

static inline u64 _Mask(bool x) { return -x; }
static inline i16 _OptI16(bool x, i16 y) { return x * y; }
static inline i32 _OptI32(bool x, i32 y) { return x * y; }
static inline i64 _OptI64(bool x, i64 y) { return x * y; }
static inline u16 _OptU16(bool x, u16 y) { return x * y; }
static inline u32 _OptU32(bool x, u32 y) { return x * y; }
static inline u64 _OptU64(bool x, u64 y) { return x * y; }

static inline u64 _First0BitU64(u64 x) { return ~x & (x+1); }
static inline u64 _First1BitU64(u64 x) { return x & ~(x-1); }
static inline u8 _First0PosU64(u64 x) { return _PopcountU64(_First0BitU64(x)-1); }
static inline u8 _First1PosU64(u64 x) { return _PopcountU64(_First1BitU64(x)-1); }
static inline u8 _PopcountBeforeU64(u64 x, u8 i) {
	return _PopcountU64(x & (((u64)1<<i)-1));
}
static inline u64 _Flag64(u64 i) { return (u64)1 << i; }
static inline u32 _Flag(u32 i) { return (u32)1 << i; }

#ifndef CACHELINE
/// Cacheline size. 64 on almost all devices. Overwrite with -DCACHELINE=...
#define CACHELINE 64u
#endif

#define SIMD 16u

#ifndef CORE_COUNT
#define CORE_COUNT 4u
#endif

#define CACHELINED alignas(CACHELINE)
#define SIMDED     alignas(SIMD)


#ifdef __cplusplus
#define EXPORT __attribute__((visibility("default"))) extern "C"
#define IMPORT __attribute__((import_module(IMPORT_MODULE_NAME))) extern "C"
#else
#define EXPORT __attribute__((visibility("default")))
#define IMPORT __attribute__((import_module(IMPORT_MODULE_NAME))) extern
#endif

#define EXPORT_GLOBAL(type, name) \
	type name; \
	EXPORT type volatile *_get_##type##_##name() { return &name; }
#define EXPORT_GLOBAL_AS(orig_name, export_name) \
EXPORT void volatile *_get_##u8##_##export_name() { return &orig_name; }

#define EXPORT_GLOBAL_ARRAY(type, name, size) \
	type name[size]; \
	EXPORT type volatile *_get_##type##array_##name() { return name; } \
	EXPORT u32 _count_##name() { return size; }

#define EXPORT_GLOBAL_ARRAY_AS(type, orig_name, export_name) \
	EXPORT type volatile *_get_##type##array_##export_name() { return orig_name; } \
	EXPORT u32 _count_##export_name() { return _Countof(orig_name); }

#define _Countof(x) (sizeof(x) / sizeof((x)[0]))
#define _Offsetof(type,field) ((u64)&((type *)0)->field)

#ifndef NULL
#define NULL nullptr
#else
#error NULL already defined
#endif

static inline unsigned memcpy(
	void * __restrict dst,
	void const * __restrict src,
	unsigned count)
{
	__builtin_memcpy(dst, src, count);
	return count;
}

#define memcpy_strlit(a, str) memcpy(a, str, sizeof(str)-1)

static inline void memset(
	void * __restrict dst,
	u8 byte,
	unsigned count)
{
	__builtin_memset(dst, byte, count);
}

static inline void memmove(
	void * dst,
	void const * src,
	unsigned count)
{
	__builtin_memmove(dst, src, count);
}

#endif