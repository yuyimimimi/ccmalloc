#ifndef __MEMORY_POOL_H_
#define __MEMORY_POOL_H_

#include "memory_pool.h"

struct memory_pool_manager
{
    spinlock_t useful_list_lock;       
    size_t   block_size;
    size_t   block_mmap_page_size;    
    void *mmap_struct;
    memory_auto_mmap_fn     data_mmap_fn;
    memory_auto_unmmap_fn   data_unmap_fn;  
    struct memory_pool* useful_blocks;   
    struct memory_pool* useful_blocks_tail; 
    memory_deallocator_t    this_free_fn;
};

static inline void __add_useful_memory_pool(struct memory_pool* memory_pool, struct memory_pool_manager* pool) 
{    
    memory_pool->prev = NULL;
    memory_pool->next = NULL;        
    memory_pool->flag = useful_block;   
    spin_lock(&pool->useful_list_lock);
    if (pool->useful_blocks_tail == NULL) 
    {
        pool->useful_blocks = memory_pool;
        pool->useful_blocks_tail = memory_pool;
    }
    else
    {
        pool->useful_blocks_tail->next = memory_pool;
        pool->useful_blocks_tail = memory_pool;
    }
    spin_unlock(&pool->useful_list_lock);
}

static inline struct memory_pool* __get_useful_memory_pool(struct memory_pool_manager* pool)
{
    struct memory_pool* head_node;

    spin_lock(&pool->useful_list_lock);
    if ((pool->useful_blocks != pool->useful_blocks_tail)) {          
        head_node = pool->useful_blocks;
        pool->useful_blocks = pool->useful_blocks->next;
    }
    else if (!pool->useful_blocks) {                                   
        spin_unlock(&pool->useful_list_lock);
        return NULL;
    }
    else 
    {
        head_node = pool->useful_blocks;
        pool->useful_blocks = NULL;
        pool->useful_blocks_tail = NULL;
    }
    spin_unlock(&pool->useful_list_lock);
    
    if(head_node->empty_list == NULL)
    {
        spin_lock(&head_node->recyle_list_lock);
        head_node->empty_list = head_node->recyle_list;
        head_node->recyle_list = NULL;
        spin_unlock(&head_node->recyle_list_lock);
    }
    
    return head_node;
}


static inline struct memory_pool* __try_get_empty_memory_pool(struct memory_pool_manager* pool)
{
    struct memory_pool* use_block = __get_useful_memory_pool(pool);   
    if (use_block == NULL) {                         
        return (struct memory_pool*)NULL;        
    }
    if (memory_pool_is_empty(use_block))
        return use_block;
    else{
        __add_useful_memory_pool(use_block, pool); 
        return (struct memory_pool*)0x01;                              
    }
}


static int memory_pool_manager_init(
    struct memory_pool_manager* new,  size_t block_size, size_t mmap_page_size,
    void* mmap_struct,
    memory_auto_mmap_fn     data_mmap_fn,
    memory_auto_unmmap_fn   data_unmap_fn  
)
{
    new->block_size = block_size;
    new->block_mmap_page_size = mmap_page_size;
    new->mmap_struct = mmap_struct;
    new->data_mmap_fn = data_mmap_fn;
    new->data_unmap_fn = data_unmap_fn;
    new->useful_blocks = NULL;
    new->useful_blocks_tail = NULL;
    spin_lock_init(&new->useful_list_lock);

    return 0;
}



// static struct memory_pool_manager* memory_pool_manager_create (
//                     size_t block_size, uint16_t  block_expend_number,
//                     memory_allocator_t    data_alloc_fn, memory_deallocator_t   data_free_fn,
//                     memory_allocator_t    this_alloc_fn, memory_deallocator_t   this_free_fn
// )
// {
//     struct memory_pool_manager* new = this_alloc_fn(sizeof(struct memory_pool_manager));
//     if(new ==NULL){
//         return NULL;
//     }
//     new->this_free_fn = this_free_fn;
//     memory_pool_manager_init(new,block_size,block_expend_number,data_alloc_fn,data_free_fn);
//     return new;
// }

static inline struct memory_pool* memory_pool_manager_get_orphan_pool(struct memory_pool_manager* pool)
{
    struct memory_pool* use_block = __get_useful_memory_pool(pool);   
    if (use_block == NULL) 
    {          
        use_block = memory_pool_create( pool->block_size, pool->block_mmap_page_size,
                                        pool->mmap_struct, pool->data_mmap_fn,pool->data_unmap_fn);
        if (use_block == NULL)return NULL; 
        use_block->memory_pool = pool;      
    }
    return use_block;
}

static inline void drop_memory_pool(struct memory_pool* this)
{
    spin_lock(&this->operation_lock);
    this->flag = limbo_block;   
    spin_unlock(&this->operation_lock);
}

static inline int memory_pool_manager_save_pool(struct memory_pool_manager* pool, struct memory_pool* use_block)
{
    if ( use_block == NULL) return -1;
    if (pool == NULL) {
        pool = use_block->memory_pool;
    }
    if (memory_pool_is_full(use_block))
    {
        drop_memory_pool(use_block); 
    }
    else
    {
       __add_useful_memory_pool(use_block, pool);    
    }
    return 0;
}

static inline int memory_pool_manager_add_new_pool(struct memory_pool_manager* pool)
{
    if (pool == NULL) {
        return -1;
    }
    struct memory_pool* use_block = memory_pool_create( pool->block_size, pool->block_mmap_page_size,
                                        pool->mmap_struct, pool->data_mmap_fn,pool->data_unmap_fn);
    if (use_block == NULL)return -ENOMEM; 
    use_block->memory_pool = pool;      
    __add_useful_memory_pool(use_block, pool);    
    return 0;
}



static inline void* memory_pool_manager_direct_alloc(struct memory_pool_manager* pool)
{
    struct memory_pool* use_block = __get_useful_memory_pool(pool);  
    if (use_block == NULL)
    {                                                 
        use_block = memory_pool_create( pool->block_size, pool->block_mmap_page_size,
                                        pool->mmap_struct, pool->data_mmap_fn,pool->data_unmap_fn);
        if (use_block == NULL)return NULL; 
        use_block->memory_pool = pool;                                      
    }

    void* data = memory_pool_alloc(use_block);                               

    if (memory_pool_is_full(use_block))
    {
        drop_memory_pool(use_block); 
    }
    
    else
        __add_useful_memory_pool(use_block, pool);                          
    return data;
}


static int memory_pool_manager_try_release_cashe(struct memory_pool_manager* pool, int release_times, int retry_times)
{
    int release_count = 0;
    int retry_count = 0;
    struct memory_pool* empty;
    while (1)
    {
        empty = __try_get_empty_memory_pool(pool);
        if (empty == NULL) {
            return release_count;
        }
        else if (empty == (struct memory_pool*)0x01) {
            retry_count++;
        }
        else
        {
            memory_pool_destroy(empty, 0);
            release_count++;
        }
        if (retry_count >= retry_times)
        {
            return release_count;
        }
        if (release_count >= release_times)
        {
            return release_count;
        }
    }
}

static void memory_pool_mannager_clean(struct memory_pool_manager* pool, int flag) //只用于初始化阶段回退
{
    struct memory_pool* mempool;
    while (pool->useful_blocks)
    {
        mempool = pool->useful_blocks;
        pool->useful_blocks = mempool->next;
        memory_pool_destroy(mempool, flag);
    }
}

// static void memory_pool_mannager_destory(struct memory_pool_manager* pool, int flag) 
// {
//     memory_pool_mannager_clean(pool,flag);
//     pool->this_free_fn(pool);
// }


static inline void memory_pool_mannager_free(struct memory_pool* mempool ,void* addr)
{
    memory_pool_free(mempool,addr);
    
    if(mempool->flag != limbo_block)
    return;

    spin_lock(&mempool->operation_lock);                                                
    if (mempool->flag == limbo_block){
        if(!memory_pool_is_full(mempool)){
            __add_useful_memory_pool(mempool, mempool->memory_pool);
        }
    }
    spin_unlock(&mempool->operation_lock);
}

#endif // __MEMORY_POOL_H_


