
#include <dirent.h>
#include <fcntl.h>
#include "posix_xbox.h"
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#include <cerrno>
#include <threads.h>
#include <zlib.h>
#include <cstdio>
#include <cstring>

namespace {
struct Path {
    char s[320];
    explicit Path(const char* p) {
        int n = 0;
        if (!strchr(p, ':')) { memcpy(s, "D:\\", 3); n = 3; }
        if (p[0] == '.' && (p[1] == '/' || !p[1])) p++;
        for (; *p && n < (int)sizeof s - 1; p++) {
            const char c = *p == '/' ? '\\' : *p;
            if (c == '\\' && n && s[n - 1] == '\\') continue;
            s[n++] = c;
        }
        if (n > 3 && s[n - 1] == '\\') n--;
        s[n] = 0;
    }
    operator const char*() const { return s; }
};
const int FD_FOLDER = 0x7FFFFFF0;
bool flushFile(HANDLE h) { IO_STATUS_BLOCK io; return NT_SUCCESS(NtFlushBuffersFile(h, &io)); }
time_t unixTime(const FILETIME& t) {
    const unsigned long long v = (unsigned long long)t.dwHighDateTime << 32 | t.dwLowDateTime;
    return v ? (time_t)(v / 10000000ULL - 11644473600ULL) : 0;
}
}

int open(const char* path, int flags, int) {
    const Path p(path);
    const DWORD acc = (flags & 3) == O_RDONLY ? GENERIC_READ : (flags & 3) == O_WRONLY ? GENERIC_WRITE : GENERIC_READ | GENERIC_WRITE;
    const DWORD how = flags & O_CREAT ? (flags & O_TRUNC ? CREATE_ALWAYS : OPEN_ALWAYS) : OPEN_EXISTING;
    const HANDLE h = CreateFileA(p, acc, FILE_SHARE_READ, 0, how, FILE_ATTRIBUTE_NORMAL, 0);
    if (h == INVALID_HANDLE_VALUE) {
        const DWORD a = GetFileAttributesA(p);
        return (flags & 3) == O_RDONLY && a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY) ? FD_FOLDER : -1;
    }
    if (flags & O_APPEND) SetFilePointer(h, 0, 0, FILE_END);
    return (int)h;
}
int read(int fd, void* p, unsigned int n) { DWORD k = 0; return ReadFile((HANDLE)fd, p, n, &k, 0) ? (int)k : -1; }
int write(int fd, const void* p, unsigned int n) { DWORD k = 0; return WriteFile((HANDLE)fd, p, n, &k, 0) ? (int)k : -1; }
long lseek(int fd, long at, int whence) {
    return (long)SetFilePointer((HANDLE)fd, at, 0, whence == SEEK_SET ? FILE_BEGIN : whence == SEEK_CUR ? FILE_CURRENT : FILE_END);
}
int close(int fd) { return fd == FD_FOLDER || CloseHandle((HANDLE)fd) ? 0 : -1; }
int fsync(int fd) { return fd == FD_FOLDER || flushFile((HANDLE)fd) ? 0 : -1; }
int fileno(FILE* f) { return (int)f->handle; }
int unlink(const char* path) { return DeleteFileA(Path(path)) ? 0 : -1; }
int rmdir(const char* path) { return RemoveDirectoryA(Path(path)) ? 0 : -1; }
int mkdir(const char* path, int) { return CreateDirectoryA(Path(path), 0) ? 0 : -1; }
int access(const char* path, int) { return GetFileAttributesA(Path(path)) != INVALID_FILE_ATTRIBUTES ? 0 : -1; }
int usleep(unsigned int us) { Sleep((us + 999) / 1000); return 0; }
int stat(const char* path, struct stat* st) {
    const Path p(path);
    memset(st, 0, sizeof *st);
    WIN32_FILE_ATTRIBUTE_DATA a;
    if (!GetFileAttributesExA(p, GetFileExInfoStandard, &a)) return -1;
    st->st_mode = a.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY ? 0x4000 : 0x8000;
    st->st_size = (long)a.nFileSizeLow;
    st->st_mtime = unixTime(a.ftLastWriteTime);
    return 0;
}

struct DIR { HANDLE h; bool first; WIN32_FIND_DATAA d; dirent e; };
DIR* opendir(const char* path) {
    const Path p(path);
    const DWORD a = GetFileAttributesA(p);
    if (strlen(p) > 3 && (a == INVALID_FILE_ATTRIBUTES || !(a & FILE_ATTRIBUTE_DIRECTORY))) return 0;
    DIR* d = (DIR*)malloc(sizeof(DIR));
    if (!d) return 0;
    char all[330];
    snprintf(all, sizeof all, "%s\\*", (const char*)p);
    d->h = FindFirstFileA(Path(all), &d->d);
    d->first = true;
    return d;
}
dirent* readdir(DIR* d) {
    if (d->h == INVALID_HANDLE_VALUE || (!d->first && !FindNextFileA(d->h, &d->d))) return 0;
    d->first = false;
    d->e.d_type = d->d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY ? DT_DIR : DT_REG;
    snprintf(d->e.d_name, sizeof d->e.d_name, "%s", d->d.cFileName);
    return &d->e;
}
int closedir(DIR* d) { if (d->h != INVALID_HANDLE_VALUE) FindClose(d->h); free(d); return 0; }

namespace {
struct MemFile { const char* data; long size, at; } s_mem[4];
MemFile* memOf(void* h) { return h >= (void*)s_mem && h < (void*)(s_mem + 4) ? (MemFile*)h : 0; }
int handleRead(FILE* f, void* p, unsigned int n) {
    if (MemFile* m = memOf(f->handle)) {
        if ((long)n > m->size - m->at) n = (unsigned int)(m->size - m->at);
        memcpy(p, m->data + m->at, n);
        m->at += (long)n;
        return (int)n;
    }
    return read((int)f->handle, p, n);
}
bool handleWrite(FILE* f, const void* p, unsigned int n) {
    if (f->handle != INVALID_HANDLE_VALUE) return write((int)f->handle, p, n) == (int)n;
    for (const char* c = (const char*)p; n;) {
        const unsigned int k = n < 400 ? n : 400;
        DbgPrint("%.*s", (int)k, c);
        c += k; n -= k;
    }
    return true;
}
}
extern "C" {
void* _PDCLIB_open(const char* name, unsigned int mode) {
    const bool w = mode & _PDCLIB_FWRITE, a = mode & _PDCLIB_FAPPEND, rw = mode & _PDCLIB_FRW;
    const DWORD acc = rw ? GENERIC_READ | GENERIC_WRITE : w || a ? GENERIC_WRITE : GENERIC_READ;
    const HANDLE h = CreateFileA(Path(name), acc, FILE_SHARE_READ, 0, a ? OPEN_ALWAYS : w ? CREATE_ALWAYS : OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
    if (h == INVALID_HANDLE_VALUE) errno = ENOENT;
    else if (a) SetFilePointer(h, 0, 0, FILE_END);
    return h;
}
int _PDCLIB_close(void* h) {
    if (MemFile* m = memOf(h)) { m->data = 0; return 0; }
    return CloseHandle(h) ? 0 : -1;
}
int _PDCLIB_fillbuffer(FILE* f) {
    const int n = handleRead(f, f->buffer, f->bufsize);
    if (n <= 0) { f->status |= n ? _PDCLIB_ERRORFLAG : _PDCLIB_EOFFLAG; return EOF; }
    f->pos.offset += n;
    f->bufend = n;
    f->bufidx = 0;
    return 0;
}
int _PDCLIB_flushbuffer(FILE* f) {
    const unsigned int n = f->bufidx;
    f->bufidx = 0;
    if (!n) return 0;
    if (!handleWrite(f, f->buffer, n)) { f->status |= _PDCLIB_ERRORFLAG; return EOF; }
    f->pos.offset += n;
    return 0;
}
_PDCLIB_int64_t _PDCLIB_seek(FILE* f, _PDCLIB_int64_t at, int whence) {
    long to;
    if (MemFile* m = memOf(f->handle)) {
        to = (long)at + (whence == SEEK_SET ? 0 : whence == SEEK_CUR ? m->at : m->size);
        if (to < 0 || to > m->size) return EOF;
        m->at = to;
    } else if ((to = lseek((int)f->handle, (long)at, whence)) < 0) return EOF;
    f->ungetidx = f->bufidx = f->bufend = 0;
    return f->pos.offset = to;
}
int _PDCLIB_rename(const char* from, const char* to) { return MoveFileA(Path(from), Path(to)) ? 0 : -1; }
int remove(const char* name) { return DeleteFileA(Path(name)) ? 0 : -1; }
int _PDCLIB_prepread(FILE* f);
int _PDCLIB_prepwrite(FILE* f);

size_t fread(void* p, size_t size, size_t count, FILE* f) {
    const size_t want = size * count;
    size_t got = 0;
    if (!want) return 0;
    mtx_lock(&f->mtx);
    if (_PDCLIB_prepread(f) != EOF)
        while (got < want) {
            char* const to = (char*)p + got;
            const size_t left = want - got, ready = f->bufend - f->bufidx;
            if (ready) {
                const size_t n = ready < left ? ready : left;
                memcpy(to, f->buffer + f->bufidx, n);
                f->bufidx += n; got += n;
            } else if (left >= f->bufsize) {
                const int n = handleRead(f, to, left);
                if (n <= 0) { f->status |= n ? _PDCLIB_ERRORFLAG : _PDCLIB_EOFFLAG; break; }
                f->pos.offset += n; f->bufidx = f->bufend = 0; got += n;
            } else if (_PDCLIB_fillbuffer(f) == EOF) break;
        }
    mtx_unlock(&f->mtx);
    return got / size;
}
size_t fwrite(const void* p, size_t size, size_t count, FILE* f) {
    const size_t all = size * count;
    if (!all) return 0;
    bool ok = true;
    mtx_lock(&f->mtx);
    if (_PDCLIB_prepwrite(f) == EOF) ok = false;
    else {
        if (f->bufidx + all > f->bufsize) ok = _PDCLIB_flushbuffer(f) != EOF;
        if (ok && all >= f->bufsize) {
            ok = handleWrite(f, p, all);
            if (ok) f->pos.offset += all; else f->status |= _PDCLIB_ERRORFLAG;
        } else if (ok) {
            memcpy(f->buffer + f->bufidx, p, all);
            f->bufidx += all;
            if (f->bufidx == f->bufsize || f->handle == INVALID_HANDLE_VALUE) ok = _PDCLIB_flushbuffer(f) != EOF;
        }
    }
    mtx_unlock(&f->mtx);
    return ok ? count : 0;
}

static voidpf zAlloc(voidpf, uInt n, uInt size) { return malloc((size_t)n * size); }
static void zFree(voidpf, voidpf p) { free(p); }
int ZEXPORT uncompress(Bytef* to, uLongf* toLen, const Bytef* from, uLong fromLen) {
    z_stream s;
    memset(&s, 0, sizeof s);
    s.zalloc = zAlloc; s.zfree = zFree;
    s.next_in = (Bytef*)from; s.avail_in = (uInt)fromLen;
    s.next_out = to; s.avail_out = (uInt)*toLen;
    int e = inflateInit(&s);
    if (e != Z_OK) return e;
    e = inflate(&s, Z_FINISH);
    *toLen = s.total_out;
    inflateEnd(&s);
    return e == Z_STREAM_END ? Z_OK : e == Z_OK ? Z_BUF_ERROR : e;
}

void* memcpy(void* d, const void* s, size_t n) {
    void* const r = d;
    size_t c = n >> 2;
    __asm__ __volatile__("rep movsl" : "+D"(d), "+S"(s), "+c"(c) : : "memory");
    c = n & 3;
    __asm__ __volatile__("rep movsb" : "+D"(d), "+S"(s), "+c"(c) : : "memory");
    return r;
}
void* memset(void* d, int v, size_t n) {
    void* const r = d;
    const unsigned int w = (unsigned char)v * 0x01010101u;
    size_t c = n >> 2;
    __asm__ __volatile__("rep stosl" : "+D"(d), "+c"(c) : "a"(w) : "memory");
    c = n & 3;
    __asm__ __volatile__("rep stosb" : "+D"(d), "+c"(c) : "a"(w) : "memory");
    return r;
}
void* memmove(void* d, const void* s, size_t n) {
    if ((char*)d <= (const char*)s || (char*)d >= (const char*)s + n) return memcpy(d, s, n);
    char* de = (char*)d + n - 1; const char* se = (const char*)s + n - 1;
    __asm__ __volatile__("std; rep movsb; cld" : "+D"(de), "+S"(se), "+c"(n) : : "memory");
    return d;
}
}
FILE* fmemopen(void* data, size_t size, const char*) {
    static CRITICAL_SECTION lock;
    static bool up = (InitializeCriticalSection(&lock), true);
    (void)up;
    MemFile* m = 0;
    EnterCriticalSection(&lock);
    for (MemFile& c : s_mem) if (!c.data) { m = &c; m->data = (const char*)data; m->size = (long)size; m->at = 0; break; }
    LeaveCriticalSection(&lock);
    if (!m) return 0;
    FILE* f = fopen("D:/default.xbe", "rb");
    if (!f) { m->data = 0; return 0; }
    CloseHandle(f->handle);
    f->handle = m;
    return f;
}

struct mallinfo mallinfo(void) {
    MM_STATISTICS s;
    s.Length = sizeof s;
    MmQueryStatistics(&s);
    struct mallinfo m;
    m.fordblks = (size_t)s.AvailablePages * 4096;
    m.arena = (size_t)s.TotalPhysicalPages * 4096;
    m.uordblks = m.arena - m.fordblks;
    return m;
}

extern "C" struct tm* localtime(const time_t* t) {
    static struct tm r;
    const unsigned long long v = ((unsigned long long)*t + 11644473600ULL) * 10000000ULL;
    FILETIME utc = { (DWORD)v, (DWORD)(v >> 32) }, here;
    SYSTEMTIME s;
    memset(&r, 0, sizeof r);
    r.tm_year = 70; r.tm_mday = 1;
    if (!FileTimeToLocalFileTime(&utc, &here)) here = utc;
    if (!FileTimeToSystemTime(&here, &s)) return &r;
    r.tm_year = s.wYear - 1900; r.tm_mon = s.wMonth - 1; r.tm_mday = s.wDay; r.tm_wday = s.wDayOfWeek;
    r.tm_hour = s.wHour; r.tm_min = s.wMinute; r.tm_sec = s.wSecond;
    return &r;
}
