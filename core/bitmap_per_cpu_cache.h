#ifndef __BITMAP_PER_CPU_BUFFER
#define __BITMAP_PER_CPU_BUFFER

#include "bitmap_memory_pool_manager.h"
#include "bitmap_memory_pool_local_cache.h"


struct bitmap_per_cpu_cache 
{
    spinlock_t      cache_lock;
    struct bitmap_memory_pool_cache cache;
}__attribute__((aligned(64)));


struct bitmap_memory_pool_manager_with_per_cpu_cache 
{
    int cpu_number;
    struct bitmap_memory_pool_manager memory_pool_manager;
}__attribute__((aligned(64)));


static int bitmap_per_cpu_cache_init(
    size_t block_size , size_t mmap_page_size                    ,int cpu_core_number,
    struct bitmap_memory_pool_manager_with_per_cpu_cache* new,
    void* mmap_struct , memory_auto_mmap_fn     data_mmap_fn     , memory_auto_unmmap_fn   data_unmap_fn ,
    int Pre_allocation
)
{
    size_t alloc_blocks = bitmap_memory_pool_get_alloc_blocks(block_size,mmap_page_size);
    bitmap_memory_pool_manager_init(&new->memory_pool_manager,block_size,mmap_page_size,mmap_struct,static_page_manager_alloc,static_page_manager_free);
    struct bitmap_per_cpu_cache* per_cpu_cache =(struct bitmap_per_cpu_cache* )((char*)new + sizeof(struct bitmap_memory_pool_manager_with_per_cpu_cache));
    new->cpu_number = cpu_core_number;   
    struct bitmap_memory_pool* memory_pool;
    for(int i = 0;i<cpu_core_number;i++) //填充缓冲区
    {
        spin_lock_init(&per_cpu_cache[i].cache_lock);
        memory_pool = bitmap_memory_pool_manager_get_orphan_pool(&new->memory_pool_manager);
        bitmap_memory_pool_cache_load_new_memory_pool(&per_cpu_cache[i].cache,memory_pool);

        if(per_cpu_cache[i].cache.memory_pool == NULL)
        {
            for(int j = 0;j<i;j++){
                bitmap_memory_pool_destroy(per_cpu_cache[j].cache.memory_pool,0);
            }
            bitmap_memory_pool_manager_clean(&new->memory_pool_manager,0);
            return -1;
        }
    }

    for(int i =0;i<new->cpu_number*Pre_allocation;i++){
        bitmap_memory_pool_manager_add_new_pool(&new->memory_pool_manager);   
    }
    return 0; 
}



static inline size_t bitmap_memory_pool_manager_get_size(int cpu_core_number){
    size_t size =  sizeof(struct bitmap_memory_pool_manager_with_per_cpu_cache)+cpu_core_number*sizeof(struct bitmap_per_cpu_cache);
    return size;
}

static inline void* bitmap_per_cpu_cache_alloc(struct bitmap_memory_pool_manager_with_per_cpu_cache* this,size_t size,int cpu_number)
{  
    struct bitmap_per_cpu_cache* per_cpu_cache = (struct bitmap_per_cpu_cache* )((char*)this + sizeof(struct bitmap_memory_pool_manager_with_per_cpu_cache));
    struct bitmap_per_cpu_cache *cache =  &per_cpu_cache[cpu_number].cache;
    spin_lock(&per_cpu_cache[cpu_number].cache_lock);
    void* data = bitmap_memory_pool_cache_alloc(cache);
    if(bitmap_memory_pool_cache_is_full(cache))
    {
        struct bitmap_memory_pool* memory_pool = bitmap_memory_pool_manager_get_orphan_pool(&this->memory_pool_manager);
        if(memory_pool == NULL){
            spin_unlock(&per_cpu_cache[cpu_number].cache_lock);
            return data;
        }
        bitmap_memory_pool_cache_remove_memory_pool(cache);
        bitmap_memory_pool_cache_load_new_memory_pool(cache,memory_pool);
    }
    spin_unlock(&per_cpu_cache[cpu_number].cache_lock);
    return data;
}


static inline void bitmap_per_cpu_buffer_free(struct bitmap_memory_pool *mempool,void* address)
{
    bitmap_memory_pool_manager_free(mempool,address);
}

static void bitmap_per_cpu_buffer_delete(struct bitmap_memory_pool_manager_with_per_cpu_cache* this)
{
    struct bitmap_per_cpu_cache* per_cpu_buffer = (struct bitmap_per_cpu_cache* )((char*)this + sizeof(struct bitmap_memory_pool_manager_with_per_cpu_cache));
   
    for(int j = 0;j < this->cpu_number;j++) //先清空缓存
    {
        bitmap_memory_pool_destroy(per_cpu_buffer[j].cache.memory_pool,1); //强制删除，不验证是否清空
    }
    bitmap_memory_pool_manager_clean(&this->memory_pool_manager,1); 
}

#endif
