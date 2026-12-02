

#ifndef CCMALLOC_H_
#define CCMALLOC_H_

#include <stdint.h>
#include<stdio.h>
#include "../port/per_cpu_sim.h"
#include "../port/spinlock.h"
#include "../port/mutex.h"
#include "../port/errno.h"
#include "../port/mmap.h"
#include "../config/memory_pool_config.h"
#include "init_heaper.h"
#include "static_page_manager.h"
#include "math.h"
#include "bitmap_per_cpu_cache.h"
#include "buddy.h"
#include <sys/mman.h>
#include "page.h"



#include "per_cpu_cache.h"


struct thread_alloc_state 
{
    int cpu_number;
    struct bitmap_memory_pool_manager_with_per_cpu_cache* big_cache_start;
    size_t big_cache_each_size;
    struct memory_pool_manager_with_per_cpu_cache* small_cache_start;
    size_t small_cache_each_size;
    void*  ccmalloc_small_page_mmap_start_address;
};  




struct ccmalloc 
{
    void* page_memory_map_sart_address;      //页表映射起始地址,此处为用于内部页分配的起始基地址
    int cpu_core_number;                     //系统活跃cpu核心数量

    struct bitmap_memory_pool_manager_with_per_cpu_cache* big_cache_start;
    size_t big_cache_each_size;

    struct memory_pool_manager_with_per_cpu_cache* small_cache_start;
    size_t small_cache_each_size;
    
    size_t small_size;                       //小于该数值的为小对象
    size_t big_size;                         //大于该数值的为大对象
    void (*out_put_log)(char *data,...);
    struct ccmalloc_config *config;
    memory_mmap_fn   mmap_fn;
    memory_unmmap_fn unmap_fn;     
    size_t page_barks;
    size_t eache_apge_field_size;            //每一种映射对象所拥有的地址空间大小    
    void* big_page_memory_map_sart_address;  //大页分配起始地址
    int Pre_allocation_times;
    struct buddy_system buddy;
};


void  thread_alloc_state_init(struct thread_alloc_state*this, struct ccmalloc * ccmalloc)
{
    this->cpu_number = smp_processor_id();
    this->big_cache_each_size = ccmalloc->big_cache_each_size; 
    this->big_cache_start = ccmalloc->big_cache_start;
    this->small_cache_each_size = ccmalloc->small_cache_each_size;
    this->small_cache_start = ccmalloc->small_cache_start;
    this->ccmalloc_small_page_mmap_start_address = ccmalloc->page_memory_map_sart_address;
}




 

static inline struct static_page_manager* __ccmallo_get_page_managers(struct ccmalloc* ccmalloc){
    return (struct static_page_manager*)((char*)ccmalloc + sizeof(struct ccmalloc));
}
static inline struct static_page_manager* __ccmallo_get_page_managers_address(struct ccmalloc* ccmalloc,int number){
    struct static_page_manager* head = (struct static_page_manager*)((char*)ccmalloc + sizeof(struct ccmalloc));
    return &head[number];
}

static inline struct memory_pool_manager_with_per_cpu_cache* __get_small_type_per_cpu_cache_address(struct ccmalloc *ccmalloc, int number)
{
    struct memory_pool_manager_with_per_cpu_cache* head = (struct memory_pool_manager_with_per_cpu_cache*)(
        (uint64_t)ccmalloc + sizeof(struct ccmalloc) + sizeof(struct static_page_manager) * mmap_page_array_get_array_length());
    head = (struct memory_pool_manager_with_per_cpu_cache*)((char*)head + memory_pool_manager_get_size(ccmalloc->cpu_core_number) * number);
    return (struct memory_pool_manager_with_per_cpu_cache*)(head);
}



static inline struct bitmap_memory_pool_manager_with_per_cpu_cache* __get_big_type_per_cpu_cache_address(struct ccmalloc *ccmalloc, int number)
{
    void* head = (void*)((uint64_t)ccmalloc + sizeof(struct ccmalloc));
    head = (void*)((char*)head +  sizeof(struct static_page_manager) * mmap_page_array_get_array_length());
    head = (void*)((char*)head +  memory_pool_manager_get_size(ccmalloc->cpu_core_number)        *small_sizes_array_get_array_length());
    head = (void*)((char*)head +  bitmap_memory_pool_manager_get_size(ccmalloc->cpu_core_number) * number);
    return (struct bitmap_memory_pool_manager_with_per_cpu_cache*)(head);
}



static inline size_t __ccmalloc_init_need_memory(int cpunumber)
{
    size_t size = 0;
    size += sizeof(struct ccmalloc);
    size += static_page_manager_get_size() * mmap_page_array_get_array_length();
    size += bitmap_memory_pool_manager_get_size(cpunumber)*big_sizes_array_get_array_length();
    size += memory_pool_manager_get_size(cpunumber)*small_sizes_array_get_array_length();
    return size;
}


static int __ccmalloc_page_manager_init(struct ccmalloc* this,struct static_page_manager* page_managers)
{

    void* alloc_address = this->page_memory_map_sart_address;

    for(int i =0;i< this->page_barks ; i++)
    {
        static_page_manager_init(
                                    alloc_address,
                                    (void*)((char*)alloc_address +  this->eache_apge_field_size),
                                    mmap_page_array_get_value_by_index(i),
                                    &page_managers[i],
                                    this->mmap_fn,this->unmap_fn
                                );
        alloc_address = (char*)alloc_address + this->eache_apge_field_size;
    }
    this->big_page_memory_map_sart_address = alloc_address;
    this->out_put_log("big page alloc address:%08x%08x\n", (uint64_t)this->big_page_memory_map_sart_address >> 32,this->big_page_memory_map_sart_address);
    return 0;
}




static inline struct static_page_manager* __ccmalloc_get_mmap_struct(struct ccmalloc *this,size_t size){
    struct static_page_manager* page_manager = __ccmallo_get_page_managers(this);
    int number = mmap_page_array_get_index_by_value(size);
    if(number == -1){
        this->out_put_log("no this size:%d\n",(int)size);
        while (1);
    }
    return &page_manager[number];
}

static inline void* ccmalloc_mmap(struct ccmalloc *this, size_t size)
{
    struct static_page_manager* page_manager = __ccmalloc_get_mmap_struct(this,size);
    if(page_manager == NULL) return NULL;
    return static_page_manager_alloc(page_manager);
}

static inline void ccmalloc_unmmap(struct ccmalloc *this,size_t size,void* address)
{
    struct static_page_manager* page_manager = __ccmalloc_get_mmap_struct(this,size);
    if(page_manager == NULL) return;
    static_page_manager_free(page_manager,address);
}



static int __ccmalloc_small_types_init(struct ccmalloc * ccmalloc)
{
    struct static_page_manager* page_manager = NULL;
    int flag =0;
    for ( int i = 0; i < small_sizes_array_get_array_length(); i++)
    {
        
        page_manager = __ccmalloc_get_mmap_struct(ccmalloc,small_size_expend_array_array[i]);
        if(page_manager == NULL){
            ccmalloc->out_put_log(" can not find this size:%\n",small_size_expend_array_array[i]);
            while (1);
        }
        flag = per_cpu_cache_init(small_sizes_array_get_value_by_index(i),
                                  small_size_expend_array_array[i],
                                  ccmalloc->cpu_core_number,
                                  __get_small_type_per_cpu_cache_address(ccmalloc,i),
                                  page_manager,ccmalloc->mmap_fn,ccmalloc->unmap_fn,
                                  ccmalloc->Pre_allocation_times
                            );
        if(flag < 0){
            ccmalloc->out_put_log("can not mmap this size:%d\n",(int)small_size_expend_array_array[i]);
            while(1);
        }
    }
    return 0;
}


static int __ccmalloc_big_types_init(struct ccmalloc * ccmalloc)
{
    struct static_page_manager* page_manager = NULL;
    int flag =0;

    for(int i=0;i<big_sizes_array_get_array_length();i++)
    {
        page_manager = __ccmalloc_get_mmap_struct(ccmalloc,big_size_expend_array_array[i]);
        if(page_manager == NULL){
            ccmalloc->out_put_log(" can not find this size:%d\n",(int)small_size_expend_array_array[i]);
            while (1);
        }
        flag = bitmap_per_cpu_cache_init(big_sizes_array_get_value_by_index(i),
                                        big_size_expend_array_array[i],
                                        ccmalloc->cpu_core_number,
                                        __get_big_type_per_cpu_cache_address(ccmalloc,i),
                                        page_manager,ccmalloc->mmap_fn,ccmalloc->unmap_fn,
                                        ccmalloc->Pre_allocation_times
                                        );
                    
        if(flag < 0){
            ccmalloc->out_put_log("can not mmap this size:%d\n",(int)small_size_expend_array_array[i]);
            while(1);
        }
    }
    return 0;
}

static struct ccmalloc *ccmalloc_init(struct ccmalloc_config *config)
{
    //分配内存
    size_t size = __ccmalloc_init_need_memory(nr_cpu_ids);                   //    config->out_put_log("init haper need memory size:%db,%dkb\n",size,size/1024);
    size = align_up(size,4096);                                              // config->out_put_log("init haper mmap size:%db,%dkb\n",size,size/1024); //多预留8kb
    struct ccmalloc* ccmalloc =config->mmap_fn(size,page_map_start_address);
    if(ccmalloc == NULL) return NULL;
   
    //初步填充结构体
    ccmalloc->small_size = config->small_size_set;
    ccmalloc->big_size   = config->big_size_set;
    ccmalloc->page_memory_map_sart_address = (uint64_t)page_map_start_address + size;
    ccmalloc->cpu_core_number  = nr_cpu_ids;     
    ccmalloc->out_put_log = config->out_put_log;
    ccmalloc->mmap_fn   = config->mmap_fn;
    ccmalloc->unmap_fn  = config->unmap_fn;

    ccmalloc->out_put_log("system has %d core\n",ccmalloc->cpu_core_number);

    //开始初始化初始的页管理器
    ccmalloc->eache_apge_field_size = config->eache_apge_field_size;    
    ccmalloc->page_barks = mmap_page_array_get_array_length();
    struct static_page_manager* paget_managers = __ccmallo_get_page_managers(ccmalloc); 
    int flag = __ccmalloc_page_manager_init(ccmalloc,paget_managers);
    if(flag < 0){
        ccmalloc->out_put_log("can not init page mmap\n");
        while (1);
    }

    
    ccmalloc->Pre_allocation_times = config->Pre_allocation_times;
    flag = __ccmalloc_small_types_init(ccmalloc);
    if(flag < 0){
        ccmalloc->out_put_log("can not init small size allocer\n");
        while (1);
    }
    ccmalloc->small_cache_start = __get_small_type_per_cpu_cache_address(ccmalloc,0);
    ccmalloc->small_cache_each_size =memory_pool_manager_get_size(ccmalloc->cpu_core_number);


    flag = __ccmalloc_big_types_init(ccmalloc);
    if(flag < 0){
        ccmalloc->out_put_log("can not init small size allocer\n");
        while (1);
    }
    ccmalloc->big_cache_start = __get_big_type_per_cpu_cache_address(ccmalloc,0);
    ccmalloc->big_cache_each_size = bitmap_memory_pool_manager_get_size(ccmalloc->cpu_core_number);
    size_t used_size = (size_t)__get_big_type_per_cpu_cache_address(ccmalloc,big_sizes_array_get_array_length()) - (size_t)ccmalloc;
    ccmalloc->out_put_log("ccmalloc init used %d/%d b memory for init\n",used_size,size);

    struct single_memory_area area;    
    // 初始化 256GB 逻辑空间
    single_memory_area_init(&area);
    single_memory_area_set_start(&area, (void*)BUDDY_START_ADDRESS);
    single_memory_area_set_size(&area, BUDDY_size);
    buddy_system_init(&ccmalloc->buddy,&area,0);

    return ccmalloc;
}


static inline uint64_t __rdtsc(void) 
{
    unsigned int lo, hi;
    __asm__ __volatile__ ("rdtsc" : "=a" (lo), "=d" (hi));
    return ((uint64_t)hi << 32) | lo;
}



static inline void* ccmalloc_alloc(struct ccmalloc * ccmalloc,size_t size,struct thread_alloc_state *thread_state)
{
    void* data;
    if(size == 0){
        return NULL;
    }
    else if(size <= _small_size_)
    {
        int index = small_sizes_array_find_ceil_index(size);
        struct memory_pool_manager_with_per_cpu_cache *allocer = (char*)thread_state->small_cache_start + index*thread_state->small_cache_each_size;
        data = per_cpu_cache_alloc(allocer,size,thread_state->cpu_number);
    }
    else if(size <= _big_size_)
    {
        int index = big_sizes_array_find_ceil_index(size);
        struct bitmap_memory_pool_manager_with_per_cpu_cache *allocer = (char*)thread_state->big_cache_start + index*thread_state->big_cache_each_size;
        data = bitmap_per_cpu_cache_alloc(allocer,size,thread_state->cpu_number);
    }
    else 
    {
        struct buddy_system * buddy = &ccmalloc->buddy;
        struct page * page = buddy_system_alloc_by_count(buddy,((size + (0x01ULL << CONFIG_PAGE_SHIFT) - 1) / (0x01ULL << CONFIG_PAGE_SHIFT)),0);
        if(page == NULL) return NULL;
        data = page_get_page_address(page);
    }
    return data;
}


static inline void* __ccmalloc_get_mmap_memory_block_head(struct thread_alloc_state* this,void*address)
{
    void* start_address = this->ccmalloc_small_page_mmap_start_address;
    
    size_t number = ((size_t)address - (size_t)start_address) / _eache_apge_field_size_; //获取当前内存属于第几个bark
    struct static_page_manager* page_manager = __ccmallo_get_page_managers_address((struct ccmalloc *)page_map_start_address, number);

    size_t offset = ((size_t)address - (size_t)page_manager->start_address) % page_manager->alloc_size;
    void* head_address = (char*)address - offset;
    return head_address;
}



static inline void ccmalloc_free(struct ccmalloc * ccmalloc,struct thread_alloc_state*this,void* address)
{
    if(address > page_map_start_address)
    {
        void *mempool = __ccmalloc_get_mmap_memory_block_head(this,address);
        #if free_check == 1
        if(mempool == NULL){
            this->out_put_log("this address is not useful\n");
            while (1){}
        }
        #endif
        if(bitmap_memory_pool_check_useful(mempool)){
            bitmap_memory_pool_mannager_free(mempool,address);
        }
        else if(memory_pool_check_useful(mempool)){
            memory_pool_mannager_free(mempool,address);
        }        
    }
    else 
    {
        struct page * page = buddy_system_get_page_by_address(&ccmalloc->buddy,address);
        buddy_system_free_by_count(&ccmalloc->buddy,page,page_get_count(page));
    }
}

// 尝试一次回收：遍历所有小/大对象尺寸类，把完全空闲的内存池归还操作系统。
// release_times：每个尺寸类本次最多释放的池数量。
// retry_times  ：每个尺寸类最多连续跳过的非空池次数。
// 返回值：本次实际归还给操作系统的内存池总数。
static inline int ccmalloc_try_reclaim(struct ccmalloc* ccmalloc, int release_times, int retry_times)
{
    int total = 0;

    for (int i = 0; i < small_sizes_array_get_array_length(); i++)
    {
        struct memory_pool_manager_with_per_cpu_cache* m =
            (struct memory_pool_manager_with_per_cpu_cache*)
            ((char*)ccmalloc->small_cache_start + (size_t)i * ccmalloc->small_cache_each_size);
        total += memory_pool_manager_try_release_cashe(&m->memory_pool_mannager, release_times, retry_times);
    }

    for (int i = 0; i < big_sizes_array_get_array_length(); i++)
    {
        struct bitmap_memory_pool_manager_with_per_cpu_cache* m =
            (struct bitmap_memory_pool_manager_with_per_cpu_cache*)
            ((char*)ccmalloc->big_cache_start + (size_t)i * ccmalloc->big_cache_each_size);
        total += bitmap_memory_pool_manager_try_release_cashe(&m->memory_pool_mannager, release_times, retry_times);
    }

    return total;
}


#endif 


