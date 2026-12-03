
struct memory_pool_local_cache
{
    struct memory_pool* target;
    struct __memory_block *next;
};

static inline void memory_pool_cache_load_new_memory_pool(
    struct memory_pool_local_cache* this,struct memory_pool* new)
{
    this->target = new;
    this->next = new->empty_list;
}
static inline void* memory_pool_cache_alloc(
    struct memory_pool_local_cache* this)
{
    if (this->next == NULL) return NULL; 
    void* data =this->next;
    this->next = this->next->next;
    return data;
}
static inline void  memory_pool_cache_remove_memory_pool(struct memory_pool_local_cache* this)
{
    this->target->empty_list = this->next;
    drop_memory_pool(this->target);
}

static inline int memory_pool_cache_needs_new_pool(struct memory_pool_local_cache* this) {
    if(this->next != NULL){ //如果为非空直接返回非空
		return 0;
	}
    if(this->target->empty_list == NULL){
        return 1; // 需要新内存池
    }

    spin_lock(&this->target->recycle_list_lock);
    this->next = this->target->empty_list;
    this->target->empty_list = NULL;
    spin_unlock(&this->target->recycle_list_lock);
    return (this->next == NULL) ? 1 : 0;
}

