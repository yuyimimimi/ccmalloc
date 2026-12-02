#ifndef __STATUC_PAGE_MANAGER
#define __STATUC_PAGE_MANAGER


struct empy_page_head_node {
    struct empy_page_head_node* next;
};

struct static_page_manager
{
    size_t alloc_size;
    void* start_address;
    void* end_address;
    void* end_liminit;
    spinlock_t lock;
    struct empy_page_head_node *empty_list;
    memory_mmap_fn page_mmap_fn;
    memory_unmmap_fn page_unmap_fn;
};



static inline size_t static_page_manager_get_size()
{
    size_t size = sizeof(struct static_page_manager);
    return size;
}

static int static_page_manager_init(
        void*start_address,void*end_address,size_t alloc_size,
        struct static_page_manager* page_manager,
        memory_mmap_fn page_mmap_fn,memory_unmmap_fn page_unmmap_fn  
        )
{
    page_manager->start_address = start_address;
    page_manager->end_address   = start_address;
    page_manager->end_liminit   = end_address;
    page_manager->alloc_size    = alloc_size;
    page_manager->page_mmap_fn = page_mmap_fn;
    page_manager->page_unmap_fn = page_unmmap_fn;
    page_manager->empty_list   = NULL; 
   // printf("this static page manager %d is start at address:0x%08x%08x\n",alloc_size,(uint64_t)page_manager->start_address >> 32,page_manager->start_address);
    spin_lock_init(&page_manager->lock);
    return 0;
}

static inline void* static_page_manager_alloc(struct static_page_manager* page_manager)
{
    void* page = NULL;
    void* alloc_address;

    spin_lock(&page_manager->lock);
    if(page_manager->empty_list != NULL){
        page = page_manager->empty_list;
        page_manager->empty_list = page_manager->empty_list->next; 
        spin_unlock(&page_manager->lock);
        return page;
    }
    alloc_address = page_manager->end_address;
    page_manager->end_address = (void*)((char*)page_manager->end_address +  page_manager->alloc_size);
    spin_unlock(&page_manager->lock);
    
    page = page_manager->page_mmap_fn(page_manager->alloc_size,alloc_address);
  

    return page;
}


static inline void static_page_manager_free(struct static_page_manager* page_manager,void*free_address)
{
 
   spin_lock(&page_manager->lock);
    if(page_manager->end_address == free_address){
        page_manager->end_address = (void*)((char*)page_manager->end_address - page_manager->alloc_size);
        spin_unlock(&page_manager->lock);
        page_manager->page_unmap_fn(free_address,page_manager->alloc_size);    

        return;
    }
    ((struct empy_page_head_node*)free_address)->next = page_manager->empty_list;
    page_manager->empty_list = free_address;
    spin_unlock(&page_manager->lock);
   
}


static inline void* static_page_manager_get_end_address(struct static_page_manager* page_manager)
{
    spin_lock(&page_manager->lock);
    void* end_address = page_manager->end_address;
    spin_unlock(&page_manager->lock);
    return end_address;
}

static inline size_t static_page_manager_get_alloc_size(struct static_page_manager* page_manager)
{
    return page_manager->alloc_size;
}


static inline void static_page_manager_release(struct static_page_manager* page_manager)
{

    page_manager->page_unmap_fn(page_manager->start_address, (char*)page_manager->end_address - (char*)page_manager->start_address);  

}




#endif