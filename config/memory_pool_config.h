#include "small_sizes_array.h"
#include "small_size_expend_array.h"
#include "big_sizes_array.h"
#include "big_size_expend_array.h"
#include "mmap_page_array.h"

#define linux_kernel                 0
#define windows                      0
#define linux                        1
#define _small_size_                 64
#define _big_size_                   1024*64
#define __debug
#define free_check                   0
#define __GCC__

typedef void* (*memory_allocator_t)(size_t size);
typedef void  (*memory_deallocator_t)(void* ptr);
typedef void* (*memory_mmap_fn)(size_t size,void* address);
typedef void  (*memory_unmmap_fn)(void* address,size_t size);
typedef void* (*p_memory_allocator_t)(void* alloc_fn, size_t size);
typedef void  (*p_memory_deallocator_t)(void* alloc_fn,void* ptr);
typedef void* (*memory_auto_mmap_fn)(void* alloc_struct);
typedef void  (*memory_auto_unmmap_fn)(void* alloc_struct,void*free_address);

struct ccmalloc_config 
{
    size_t  eache_apge_field_size;
    size_t  small_size_set;
    size_t  big_size_set;
    int Pre_allocation_times;
    memory_mmap_fn   mmap_fn;
    memory_unmmap_fn unmap_fn;
    void (*out_put_log)(char *data,...);
};

#define page_map_start_address 0x700000000000ULL 
#define _eache_apge_field_size_ 0x0000008000000000 //每种大小的页表范围512gb
#define BUDDY_size   ( 256ULL * 1024 * 1024 * 1024 )
#define BUDDY_START_ADDRESS ( 0x700000000000ULL -  BUDDY_size )


static struct ccmalloc_config config = 
{
    .eache_apge_field_size = _eache_apge_field_size_,      
    .small_size_set  = _small_size_,                //小对象大小定义，小于该大小的为小对象
    .big_size_set    = _big_size_,            //大对象定义
    .Pre_allocation_times = 4,             //预分配次数 
    .mmap_fn  = this_mmap,
    .unmap_fn = this_unmap,
    .out_put_log = printf
};


