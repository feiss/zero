#ifndef MOCK_SYS_MMAN_H
#define MOCK_SYS_MMAN_H
#include <stddef.h>

#define PROT_READ 1
#define PROT_WRITE 2
#define MAP_SHARED 1
#define MAP_FAILED ((void *)-1)

void *mock_mmap(void *addr, size_t length, int prot, int flags, int fd, long offset);
int mock_munmap(void *addr, size_t length);
#define mmap mock_mmap
#define munmap mock_munmap

#endif
