#ifndef MMAP_H
#define MMAP_H

#include <sys/mman.h>

static inline void* this_mmap(size_t size,void* addrsss) {
    void *addr = mmap(addrsss, size,
                     PROT_READ | PROT_WRITE,
                     MAP_ANONYMOUS | MAP_PRIVATE,
                     -1, 0);
                     
    if (addr != MAP_FAILED) {
        return addr;
    }
    return NULL;
}

static inline void this_unmap(void *ptr,size_t size) {
    munmap(ptr, size);
}


#endif