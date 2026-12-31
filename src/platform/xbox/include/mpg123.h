
#pragma once
#include <cstdlib>
#include <cstring>
#define MINIMP3_IMPLEMENTATION
#define MINIMP3_ONLY_MP3
#define MINIMP3_NO_SIMD
#include "../../../../android/third_party/minimp3.h"
enum { MPG123_OK = 0, MPG123_NEED_MORE = -10, MPG123_NEW_FORMAT = -11 };
struct mpg123_handle {
    mp3dec_t dec;
    unsigned char in[96 * 1024];
    int have, at;
    short pcm[MINIMP3_MAX_SAMPLES_PER_FRAME / 2];
    int made, given;
};
static inline mpg123_handle* mpg123_new(const char*, int*) { return (mpg123_handle*)calloc(1, sizeof(mpg123_handle)); }
static inline void mpg123_delete(mpg123_handle* h) { free(h); }
static inline void mpg123_close(mpg123_handle* h) { h->have = h->at = h->made = h->given = 0; mp3dec_init(&h->dec); }
static inline int mpg123_open_feed(mpg123_handle* h) { mpg123_close(h); return MPG123_OK; }
static inline int mpg123_buffered(const mpg123_handle* h) { return h->have - h->at; }
static inline int mpg123_feed(mpg123_handle* h, const unsigned char* p, size_t n) {
    memmove(h->in, h->in + h->at, h->have - h->at);
    h->have -= h->at; h->at = 0;
    if (h->have + n > sizeof h->in) return -1;
    memcpy(h->in + h->have, p, n);
    h->have += (int)n;
    return MPG123_OK;
}
static inline int mpg123_read(mpg123_handle* h, unsigned char* out, size_t bytes, size_t* done) {
    *done = 0;
    while (*done < bytes) {
        if (h->given == h->made) {
            mp3dec_frame_info_t info;
            const int n = mp3dec_decode_frame(&h->dec, h->in + h->at, h->have - h->at, h->pcm, &info);
            h->at += info.frame_bytes;
            h->given = 0; h->made = n;
            if (n > 0 && info.channels == 2) for (int i = 0; i < n; i++) h->pcm[i] = (short)((h->pcm[2 * i] + h->pcm[2 * i + 1]) / 2);
            if (!n) { if (info.frame_bytes) continue; return MPG123_NEED_MORE; }
        }
        int k = h->made - h->given;
        if (k > (int)((bytes - *done) / 2)) k = (int)((bytes - *done) / 2);
        if (!k) break;
        memcpy(out + *done, h->pcm + h->given, k * 2);
        h->given += k; *done += k * 2;
    }
    return MPG123_OK;
}
