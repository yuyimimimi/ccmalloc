#ifndef __PER_CPU_BUFFER
#define __PER_CPU_BUFFER

#include "memory_pool_manager.h"
#include "memory_pool_local_cache.h"

struct per_cpu_cache 
{
    spinlock_t      buffer_lock;
    struct memory_pool* memory_pool;
    struct memory_pool_local_cache cache;
}__attribute__((aligned(64)));

struct memory_pool_manager_with_per_cpu_cache 
{
    int cpu_number;
    struct memory_pool_manager memory_pool_mannager;
}__attribute__((aligned(64)));



static int per_cpu_cache_init(
    size_t block_size   ,size_t      mmap_page_size , int                    cpu_core_number,
     struct memory_pool_manager_with_per_cpu_cache* new,
    void* mmap_struct   ,memory_auto_mmap_fn   data_mmap_fn   , memory_auto_unmmap_fn  data_unmap_fn ,
    int Pre_allocation
)
{
    new->cpu_number = cpu_core_number;
         
    memory_pool_manager_init(&new->memory_pool_mannager,block_size,mmap_page_size,mmap_struct,static_page_manager_alloc,static_page_manager_free);

    struct per_cpu_cache* per_cpu_cache =(struct per_cpu_cache* )((char*)new + sizeof(struct memory_pool_manager_with_per_cpu_cache));

    for(int i = 0;i<cpu_core_number;i++) //填充缓冲区
    {
        spin_lock_init(&per_cpu_cache[i].buffer_lock);
        per_cpu_cache[i].memory_pool = memory_pool_manager_get_orphan_pool(&new->memory_pool_mannager);
        if(per_cpu_cache[i].memory_pool == NULL)
        {
            for(int j = 0;j<i;j++){
                memory_pool_destroy(per_cpu_cache[j].memory_pool,0);
            }
            memory_pool_mannager_clean(&new->memory_pool_mannager,0);
            return -1;
        }
    }
    return 0; 
}


static inline size_t  memory_pool_manager_get_size(int cpu_core_number)
{
    size_t size = sizeof(struct memory_pool_manager_with_per_cpu_cache)+cpu_core_number*sizeof(struct per_cpu_cache);
    return size;
}




static inline void* per_cpu_cache_alloc(struct memory_pool_manager_with_per_cpu_cache* this,size_t size,int cpu_number)
{
    struct per_cpu_cache* per_cpu_cache = (struct per_cpu_cache* )((char*)this + sizeof(struct memory_pool_manager_with_per_cpu_cache));
    spin_lock(&per_cpu_cache[cpu_number].buffer_lock);
    struct memory_pool* memory_pool = per_cpu_cache[cpu_number].memory_pool;
    void* data = memory_pool_alloc(memory_pool);
    if (memory_pool_is_full(memory_pool))                  //满了直接丢弃
    {
        per_cpu_cache[cpu_number].memory_pool = memory_pool_manager_get_orphan_pool(&this->memory_pool_mannager);
        if(per_cpu_cache[cpu_number].memory_pool == NULL){ //正常情况不会为null  
            per_cpu_cache[cpu_number].memory_pool = memory_pool;
            spin_unlock(&per_cpu_cache[cpu_number].buffer_lock);
            return data;
        }
        drop_memory_pool(memory_pool);
    }
    spin_unlock(&per_cpu_cache[cpu_number].buffer_lock);
    return data; 
}


static inline void per_cpu_buffer_free(struct memory_pool *mempool,void* address)
{
    memory_pool_mannager_free(mempool,address);
}

static inline void per_cpu_buffer_delete(struct memory_pool_manager_with_per_cpu_cache* this)
{
    struct per_cpu_cache* per_cpu_buffer = (struct per_cpu_cache* )((char*)this + sizeof(struct memory_pool_manager_with_per_cpu_cache));
    for(int j = 0;j<this->cpu_number;j++){ //先清空缓存
        memory_pool_destroy(per_cpu_buffer[j].memory_pool,0);
    }
    memory_pool_mannager_clean(&this->memory_pool_mannager,0); 
}

#endif
