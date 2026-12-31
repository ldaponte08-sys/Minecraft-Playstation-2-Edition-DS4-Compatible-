
#pragma once
enum { O_RDONLY = 0, O_WRONLY = 1, O_RDWR = 2, O_APPEND = 8, O_CREAT = 0x100, O_TRUNC = 0x200 };
int open(const char* path, int flags, int mode = 0);
