
#include "platform/sys.h"
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#include <cstdlib>
#include <cstring>

namespace {
const int SLOTS = 16;
struct Thread {
    bool used, detached;
    volatile bool done;
    HANDLE h;
    DWORD id;
    SysThreadFn fn;
    int prio, stackBytes;
    unsigned int argSize;
    void* arg;
};
Thread s_threads[SLOTS];
int s_mainPrio = 0x20;

int winPrio(int p) {
    return p < 0x18 ? THREAD_PRIORITY_TIME_CRITICAL : p < 0x1C ? THREAD_PRIORITY_HIGHEST : p < 0x20 ? THREAD_PRIORITY_ABOVE_NORMAL :
           p == 0x20 ? THREAD_PRIORITY_NORMAL : p < 0x24 ? THREAD_PRIORITY_BELOW_NORMAL : THREAD_PRIORITY_LOWEST;
}
bool valid(SysThread t) { return t >= 0 && t < SLOTS && s_threads[t].used; }
void release(Thread& t) { if (t.h) { WaitForSingleObject(t.h, INFINITE); CloseHandle(t.h); } free(t.arg); memset(&t, 0, sizeof t); }
DWORD WINAPI trampoline(LPVOID p) {
    Thread& t = *(Thread*)p;
    t.fn(t.argSize, t.arg);
    t.done = true;
    return 0;
}
Thread* self() {
    const DWORD me = GetCurrentThreadId();
    for (Thread& t : s_threads) if (t.used && t.h && t.id == me) return &t;
    return 0;
}
}

unsigned long long sysTimeUs64() {
    static LARGE_INTEGER f, t0;
    LARGE_INTEGER t;
    if (!f.QuadPart) { QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t0); }
    QueryPerformanceCounter(&t);
    const unsigned long long d = (unsigned long long)(t.QuadPart - t0.QuadPart), q = (unsigned long long)f.QuadPart;
    return d / q * 1000000ULL + d % q * 1000000ULL / q;
}
unsigned int sysTimeUs() { return (unsigned int)sysTimeUs64(); }
void sysSleepUs(unsigned int us) { Sleep((us + 999) / 1000); }

SysThread sysThreadCreate(const char*, SysThreadFn fn, int prio, int stackBytes, int) {
    for (Thread& t : s_threads) if (t.used && t.detached && t.done) release(t);
    for (int i = 0; i < SLOTS; i++) {
        Thread& t = s_threads[i];
        if (t.used) continue;
        t.used = true; t.fn = fn; t.prio = prio;
        t.stackBytes = stackBytes + 32768;
        return i;
    }
    return -1;
}
int sysThreadStart(SysThread h, unsigned int argSize, void* argp) {
    if (!valid(h)) return -1;
    Thread& t = s_threads[h];
    if (argSize && argp) {
        t.arg = malloc(argSize);
        if (!t.arg) return -1;
        memcpy(t.arg, argp, argSize);
        t.argSize = argSize;
    }
    t.h = CreateThread(0, t.stackBytes, trampoline, &t, CREATE_SUSPENDED, &t.id);
    if (!t.h) return -1;
    SetThreadPriority(t.h, winPrio(t.prio));
    ResumeThread(t.h);
    return 0;
}
int sysThreadWaitEnd(SysThread h) {
    if (!valid(h)) return -1;
    if (s_threads[h].h) WaitForSingleObject(s_threads[h].h, INFINITE);
    return 0;
}
int sysThreadDelete(SysThread h) {
    if (!valid(h)) return -1;
    Thread& t = s_threads[h];
    if (!t.h || t.done) release(t); else t.detached = true;
    return 0;
}
void sysThreadExitDelete() { if (Thread* t = self()) t->detached = true; }
int sysThreadId() { return (int)GetCurrentThreadId(); }
int sysThreadPriority() { Thread* t = self(); return t ? t->prio : s_mainPrio; }
void sysThreadSetPriority(int prio) {
    if (Thread* t = self()) t->prio = prio; else s_mainPrio = prio;
    SetThreadPriority(GetCurrentThread(), winPrio(prio));
}

SysSema sysSemaCreate(const char*, int init, int max) { const HANDLE h = CreateSemaphore(0, init, max, 0); return h ? (int)h : -1; }
void sysSemaWait(SysSema s) { WaitForSingleObject((HANDLE)s, INFINITE); }
void sysSemaSignal(SysSema s) { ReleaseSemaphore((HANDLE)s, 1, 0); }
void sysSemaDelete(SysSema s) { CloseHandle((HANDLE)s); }

unsigned int sysFreeMem() {
    MM_STATISTICS s;
    s.Length = sizeof s;
    MmQueryStatistics(&s);
    return (unsigned int)s.AvailablePages * 4096;
}
unsigned int sysMaxFreeMem() { return sysFreeMem(); }
