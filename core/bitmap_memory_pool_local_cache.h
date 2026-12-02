
#ifndef  BITMAP_MEMORY_POOL_LOCAL_CACHE
#define BITMAP_MEMORY_POOL_LOCAL_CACHE

#include "bitmap_memory_pool.h"

struct bitmap_memory_pool_cache
{
    struct small_bitmap alloc_bitmap;
    size_t memory_pool_size;
    struct bitmap_memory_pool* memory_pool;
};

static inline void *bitmap_memory_pool_cache_alloc(struct bitmap_memory_pool_cache* this)
{
    struct small_bitmap* bitmap = &this->alloc_bitmap;
    int index = small_bitmap_find_free(bitmap);
    small_bitmap_set_1(bitmap, index);
    void* address = __bitmap_memory_pool_get_address(this->memory_pool, index, this->memory_pool_size);
    return address;
}

static inline void bitmap_memory_pool_cache_load_new_memory_pool(struct bitmap_memory_pool_cache* this,struct bitmap_memory_pool* new)
{
    this->alloc_bitmap.length = new->alloc_bitmap.length;
    this->alloc_bitmap.data  = new->alloc_bitmap.data;
    this->memory_pool_size = new->size;
    this->memory_pool = new;
}

static inline void  bitmap_memory_pool_cache_remove_memory_pool(struct bitmap_memory_pool_cache* this){
    this->memory_pool->alloc_bitmap.data = this->alloc_bitmap.data;
    bitmap_drop_memory_pool(this->memory_pool);
}

static inline int bitmap_memory_pool_cache_is_full(struct bitmap_memory_pool_cache* this) {
     if(small_bitmap_is_full(&this->alloc_bitmap) == SMALL_BITMAP_FALSE){ //如果为非空直接返回非空
		return SMALL_BITMAP_FALSE;
	}
    spin_lock(&this->memory_pool->lock);
    this->alloc_bitmap.data = this->alloc_bitmap.data &(~this->memory_pool->free_bitmap.data);
    this->memory_pool->free_bitmap.data = 0;
    spin_unlock(&this->memory_pool->lock);
    return small_bitmap_is_full(&this->alloc_bitmap);
}

#endif // !  
