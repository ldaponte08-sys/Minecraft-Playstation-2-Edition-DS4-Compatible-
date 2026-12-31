
#pragma once
#if defined(__cplusplus)
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static inline int strcasecmp(const char* a, const char* b) { return _stricmp(a, b); }
static inline int strncasecmp(const char* a, const char* b, size_t n) { return _strnicmp(a, b, n); }
#if !defined(M_PI)
#define M_PI 3.14159265358979323846
#endif

enum { F_OK = 0 };
int read(int fd, void* p, unsigned int n);
int write(int fd, const void* p, unsigned int n);
long lseek(int fd, long at, int whence);
int close(int fd);
int fsync(int fd);
int fileno(FILE* f);
FILE* fmemopen(void* data, size_t size, const char* mode);
int unlink(const char* path);
int rmdir(const char* path);
int access(const char* path, int mode);
int usleep(unsigned int us);

struct stat { unsigned int st_mode; long st_size; time_t st_mtime; };
#define S_ISDIR(m) (((m) & 0x4000) != 0)
int stat(const char* path, struct stat* st);
int mkdir(const char* path, int mode);

#define alloca(size) __builtin_alloca(size)
static inline void* memalign(size_t align, size_t n) { return aligned_alloc(align, (n + align - 1) & ~(align - 1)); }
struct mallinfo { size_t arena, uordblks, fordblks; };
struct mallinfo mallinfo(void);
#endif
