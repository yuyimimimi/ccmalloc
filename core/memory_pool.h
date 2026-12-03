#ifndef __MEMORY_POOL_H__
#define __MEMORY_POOL_H__


typedef void* (*memory_allocator_t)(size_t size);
typedef void  (*memory_deallocator_t)(void* ptr);

#define EMPTY_LIST_VERSION_MAGIC  0x6B9C1B
#define useful_block         1
#define limbo_block          2

struct __memory_block {
	struct __memory_block*next;	
};
struct memory_pool_manager;
struct memory_pool
{
	uint32_t magic;
	void* mmap_struct;
	spinlock_t operation_lock;
	spinlock_t recycle_list_lock;
	struct __memory_block* empty_list;
	struct __memory_block* recycle_list;
	int flag;           //备用标识
	size_t block_count;
	size_t this_size;
	struct memory_pool_manager* memory_pool;
	struct memory_pool* next;
	struct memory_pool* prev;
	memory_deallocator_t free_fn;
	memory_auto_unmmap_fn unmap_fn;
} __attribute__((aligned(8)));


static inline void __memory_pool_format(struct memory_pool* memory_pool, int size, size_t block_size)
{
	memory_pool->magic = EMPTY_LIST_VERSION_MAGIC;
	memory_pool->flag = 0;
	memory_pool->next = NULL;
	memory_pool->prev = NULL;
	spin_lock_init(&memory_pool->recycle_list_lock);
	spin_lock_init(&memory_pool->operation_lock);	
	memory_pool->empty_list = NULL;
	memory_pool->recycle_list = NULL;
	memory_pool->block_count = size;

	struct __memory_block* blocks = (struct __memory_block_head*)((char*)memory_pool + sizeof(struct memory_pool) + (block_size)*(size - 1));	
	
	for (int i = size; i > 0; i--){ //填充空闲链表以及初始化元数据 
		blocks->next = memory_pool->empty_list;
		memory_pool->empty_list = blocks;
		blocks = (struct __memory_block_head*)((char*)blocks - block_size);
	}
}

static __debug size_t memory_pool_get_alloc_blocks(size_t block_size,size_t this_memory_size){
	size_t block_count = (this_memory_size - sizeof(struct memory_pool))/(block_size);//计算分配大小
	return block_count;
}


static inline struct memory_pool* memory_pool_create(size_t block_size,size_t this_memory_size, //次内存池负责分配的块大小 ，此内存池自身大小
												     void* mmap_struct, memory_auto_mmap_fn mmap_fn,memory_auto_unmmap_fn unmap_fn)
{
	int block_count = (this_memory_size - sizeof(struct memory_pool))/(block_size);//计算分配大小
	struct memory_pool* memory_pool = (struct memory_pool*)mmap_fn(mmap_struct);  //映射内存
	if (!memory_pool) 
		return NULL;
	memory_pool->this_size = this_memory_size;
	memory_pool->unmap_fn = unmap_fn;
	memory_pool->mmap_struct = mmap_struct;
	__memory_pool_format(memory_pool, block_count, block_size);
	return memory_pool;
}


static inline void* memory_pool_alloc(struct memory_pool* memory_pool) 
{

	void* address = memory_pool->empty_list;
	if(address == NULL) return NULL;
	memory_pool->empty_list = *(void**)address;
	return address;
}


static inline int memory_pool_free(struct memory_pool* memory_pool,void* address)
{
	#if free_check == 1
	if( (uint64_t)address - (uint64_t)memory_pool > memory_pool->this_size){
		printf("release error block 0x%08x%08x offset:0x%d\n",(uint64_t)address >> 32,address,(uint64_t)address - (uint64_t)memory_pool);
		return;	
	}
	#endif
	
	struct __memory_block* block = address;
	spin_lock(&memory_pool->recycle_list_lock);
	block->next = memory_pool->recycle_list;
	memory_pool->recycle_list = block;
	spin_unlock(&memory_pool->recycle_list_lock);
	return 0;
}


static inline int memory_pool_is_full(struct memory_pool* memory_pool) 
{
	if(memory_pool->empty_list != NULL){	
		return 0;
	}
	spin_lock(&memory_pool->recycle_list_lock);
	if(memory_pool->recycle_list != NULL){
		memory_pool->empty_list = memory_pool->recycle_list;
		memory_pool->recycle_list = NULL;
		spin_unlock(&memory_pool->recycle_list_lock);
		return 0;
	}
	spin_unlock(&memory_pool->recycle_list_lock);
	return 1;		
}


static inline int memory_pool_is_empty(struct memory_pool* memory_pool) //必须孤儿化后使用
{
	int count = 0;
	void* next = memory_pool->empty_list;
	while (next != NULL){
		count++;
		next = *(void**)next;
	}
	next = memory_pool->recycle_list;
	while (next != NULL){
		count++;
		next = *(void**)next;
	}
	if(count == memory_pool->block_count){
		return 1;
	}
	return 0;
}

static inline int memory_pool_destroy(struct memory_pool* memory_pool, int flag) {
	if (!memory_pool)
		return -1;
	if (flag == 0 && memory_pool_is_empty(memory_pool) != 1) {
		return -1; 
	}
	memory_pool->unmap_fn(memory_pool->mmap_struct,memory_pool);
	return 0;
}

static inline int memory_pool_check_useful(struct memory_pool* memory_pool)
{
	if(memory_pool->magic == EMPTY_LIST_VERSION_MAGIC) {
		return 1;
	}
	else {
		return 0;
	}
}


#endif // __MEMORY_POOL_H__
