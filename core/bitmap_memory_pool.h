#ifndef __BITMAP_MEMORY_POOL_H__
#define __BITMAP_MEMORY_POOL_H__

#include "bitmap.h"

#define BITMAP_VERSION_MAGIC 0x5A6B7C
#define useful_block         1
#define limbo_block          2

struct bitmap_memory_pool_manager;

struct bitmap_memory_pool
{
	uint32_t magic;
	spinlock_t lock;
	struct small_bitmap free_bitmap;
	int flag;
	size_t size;
	void* mmap_struct;  
	memory_auto_unmmap_fn unmap_fn;
	spinlock_t operation_lock;
	struct small_bitmap alloc_bitmap;
	size_t this_size;
	size_t block_count;
	struct bitmap_memory_pool_manager* memory_pool;
	struct bitmap_memory_pool* next;
	struct bitmap_memory_pool* prev;
};


static inline void __bitmap_memory_pool_format(struct bitmap_memory_pool* memory_pool, int size, size_t block_size)
{
	memory_pool->magic = BITMAP_VERSION_MAGIC;
	memory_pool->block_count = size;
	memory_pool->size = block_size;
	memory_pool->flag = 0;
	memory_pool->next = NULL;
	memory_pool->prev = NULL;
	spin_lock_init(&memory_pool->lock);
	spin_lock_init(&memory_pool->operation_lock);
}

static inline void* __bitmap_memory_pool_get_address(struct bitmap_memory_pool* memory_pool, int index, size_t size) //根据块编号计算地址
{
	void* block = (void*) ((char*)memory_pool + sizeof(struct bitmap_memory_pool) + size * index);
	return block;
}


static __debug size_t bitmap_memory_pool_get_alloc_blocks(size_t block_size,size_t this_memory_size){
	size_t block_count = (this_memory_size - sizeof(struct bitmap_memory_pool))/(block_size);
	return block_count;
}


static inline struct bitmap_memory_pool* bitmap_memory_pool_create(size_t block_size,size_t this_memory_size, //次内存池负责分配的块大小 ，此内存池自身大小
												     void* mmap_struct, memory_auto_mmap_fn mmap_fn,memory_auto_unmmap_fn unmap_fn)
{
	
    int block_count = (this_memory_size - sizeof(struct bitmap_memory_pool))/(block_size);//计算分配大小
    struct bitmap_memory_pool* memory_pool = (struct bitmap_memory_pool*)mmap_fn(mmap_struct);
	if (!memory_pool) return NULL;
	if(block_count >= 64) {	
		block_count = 64;
	}

	// printf("mromry pool create block size:%d mmapsize:%d address:0x%08x%08x\n",block_size,this_memory_size,
	// (uint64_t)memory_pool >> 32,memory_pool
	// );

	small_bitmap_format(&memory_pool->alloc_bitmap, block_count);
	small_bitmap_format(&memory_pool->free_bitmap , block_count);
    memory_pool->unmap_fn = unmap_fn;
	memory_pool->mmap_struct = mmap_struct;
	memory_pool->this_size  = this_memory_size;
	__bitmap_memory_pool_format(memory_pool, block_count, block_size);

    return memory_pool;
}

static inline int bitmap_memory_pool_is_full(struct bitmap_memory_pool* memory_pool) {
	if(small_bitmap_is_full(&memory_pool->alloc_bitmap) == SMALL_BITMAP_FALSE){ //如果为非空直接返回非空
		return SMALL_BITMAP_FALSE;
	}
	spin_lock(&memory_pool->lock);
	memory_pool->alloc_bitmap.data = memory_pool->alloc_bitmap.data & (~memory_pool->free_bitmap.data);
	memory_pool->free_bitmap.data = 0;
	spin_unlock(&memory_pool->lock);
	return small_bitmap_is_full(&memory_pool->alloc_bitmap);
}

static inline int bitmap_memory_pool_free(struct bitmap_memory_pool* memory_pool,void* address)
{
	#if free_check == 1
	if( (uint64_t)address - (uint64_t)memory_pool > memory_pool->this_size){
		printf("release error block 0x%08x%08x offset:0x%d\n",(uint64_t)address >> 32,address,(uint64_t)address - (uint64_t)memory_pool);
		return;
	}
	#endif

	int block_number = ((size_t)address - (size_t)memory_pool - sizeof(struct bitmap_memory_pool)) / memory_pool->size;

	#if free_check == 1
	if(block_number >= memory_pool->free_bitmap.length)
	{
		printf("this size is not useful:%d\n",block_number);
		while (1);
	}
	#endif

	//printf("release block:%d\n",block_number);

	struct small_bitmap* bitmap = &memory_pool->free_bitmap;

	spin_lock(&memory_pool->lock);
	small_bitmap_set_1(bitmap, block_number);	
	spin_unlock(&memory_pool->lock);
	return 0;
}

static inline int bitmap_memory_pool_is_empty(struct bitmap_memory_pool* memory_pool) 
{
	spin_lock(&memory_pool->lock);
	memory_pool->alloc_bitmap.data = memory_pool->alloc_bitmap.data & (~memory_pool->free_bitmap.data);
	memory_pool->free_bitmap.data = 0;
	spin_unlock(&memory_pool->lock);
	return small_bitmap_is_empty(&memory_pool->alloc_bitmap);
}

static inline int bitmap_memory_pool_destroy(struct bitmap_memory_pool* memory_pool, int flag) {
	if (!memory_pool)
		return -1;
	if (flag == 0 && bitmap_memory_pool_is_empty(memory_pool) != 1) {
		return -1; 
	}
	memory_pool->unmap_fn(memory_pool->mmap_struct,memory_pool);
	return 0;
}

static inline int bitmap_memory_pool_check_useful(struct bitmap_memory_pool* memory_pool)
{
	if(memory_pool->magic == BITMAP_VERSION_MAGIC){
		return 1;
	}
	else return 0;
}



#endif // __MEMORY_POOL_H__
