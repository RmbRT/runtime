#ifndef __env_h_defined
#define __env_h_defined


#ifdef __cplusplus
extern "C" {
#endif

#define panic(msg) _panic(msg, __FILE__, __LINE__, __FUNCTION__)
_Noreturn void _panic(char const * msg, char const * file, unsigned line, char const * fn);

void logint(char const * msg, int x);

void * sbrk(u32 bytes, u32 alignment);

typedef void (*timer_fn_t)(u64 v0, u64 v1);
IMPORT void requestTimerMs(u32 ms, timer_fn_t handler, u64 v0, u64 v1);

IMPORT void set_window_title(char const * title, unsigned len);

#ifdef __cplusplus
}
#endif

#endif