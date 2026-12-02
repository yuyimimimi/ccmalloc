#ifndef BUDDY_SYSTEM
#define BUDDY_SYSTEM

#include "gfp_types.h"
#include "../config/autoconfig.h"
#include "../port/spinlock.h"
#include "bitops.h"
#include "page.h"
#include "single_memory_area.h"
#include "printk.h"
#include "memory_auto_mmap.h"
#include <string.h>




#define CONFIG_PHYS_ADDR_BITS    (48 - CONFIG_PAGE_SHIFT)

#define BUDDY_ALIGN_UP(addr_or_size, alignment)\
    (((addr_or_size) + (alignment) - 1) & ~((alignment) - 1))

#define BUDDY_ALIGN_DOWN(addr_or_size, alignment)\
    ((addr_or_size) & ~((alignment) - 1))


struct buddy_system 
{
    int max_offset_size;             //最大分配大小

    size_t start_address;            //记录struct page区域的起始地址,也是buddy系统逻辑管理的内存区域的起始地址

    size_t alloc_start_address;      //实际真正伙伴系统逻辑上被用于分配的起始地址

    size_t alloc_end_address;        //实际真正伙伴系统逻辑上被用于分配的结束地址

    size_t alloc_memory_max_address;    //struct page区域的栈顶,因为用于用户空间，为了防止浪费内存所以struct page不会完全被一次性格式化
    
    struct single_memory_area *area; //指向实际指向的内存块

    struct memory_auto_mmap struct_page_mmap; //struct page区域的动态拓展器

    struct memory_auto_mmap alloc_mmap; //分配区域的动态拓展器    


    struct page* index     [CONFIG_PHYS_ADDR_BITS];//从4kb开始2^n大小的空闲链表索引

    spinlock_t   index_lock[CONFIG_PHYS_ADDR_BITS];

    size_t page_count;              //struct_page数量
    
    size_t address_offset;          //地址偏移,如果实际的struct page区域被重新映射到新地址，而分配的是物理地址，则area所描述的地址应该为为映射后的地址，你需要将address_offset设置为新地址和原地址间的偏移量，用于地址换算
                                    //它会自动返回物理地址。如果是直接原地创建，它应该被设置为0
    spinlock_t expand_lock;         //用于扩展struct page区域的锁
};




/**
 * @brief 获取存放page部分的内存映射器指针
 * 
 * @param this 
 * @return struct memory_auto_mmap* 
 */
static struct memory_auto_mmap *buddy_system_get_struct_page_mmap(struct buddy_system *this){
    return &this->struct_page_mmap;
}




/**
 * @brief 获取存放实际分配空间部分的内存映射器指针
 * 
 * @param this 
 * @return struct memory_auto_mmap* 
 */
static struct memory_auto_mmap *buddy_system_get_alloc_mmap(struct buddy_system *this){
    return &this->alloc_mmap;
}



/**
 * @brief 获取最大支持分配大小
 * 
 * @param this 
 * @return size_t 
 */
static int  buddy_system_get_max_offset_size(struct buddy_system *this){
    return this->max_offset_size;
}



/**
 * @brief 配置最大支持分配大小,它会在每次添加内存时会对比历史大小自动更新为当前伙伴系统中最大的空闲页表的大小
 * 
 * @param this 
 * @param size 
 */
static void  buddy_system_set_max_offset_size(struct buddy_system *this,int size){
    if(this->max_offset_size < size) this->max_offset_size = size;
}



/**
 * @brief 获取实际被使用的地址的起始地址
 * 
 * @param this 
 * @return size_t 
 */
static size_t buddy_system_get_start_address(struct buddy_system *this){
    return this->start_address;
}



/**
 * @brief 设置实际被使用的地址的起始地址
 * 
 * @param this 
 * @return size_t 
 */
static void buddy_system_set_start_address(struct buddy_system *this,size_t start_address){
    this->start_address = start_address;
}



/**
 * @brief 获取实际用于动态分配的地址的起始地址
 * 
 * @param this 
 * @return size_t 
 */
static size_t  buddy_system_get_alloc_start_address(struct buddy_system *this){
    return this->alloc_start_address;
}



/**
 * @brief 设置用于实际动态分配的区域的起始地址
 * 
 * @param this 
 * @param alloc_start_address 
 */
static void buddy_system_set_alloc_start_address(struct buddy_system *this,size_t alloc_start_address){   
    this->alloc_start_address = alloc_start_address;
}



/**
 * @brief 获取实际用于动态分配的地址的结束地址
 * 
 * @param this 
 * @return size_t 
 */
static size_t  buddy_system_get_alloc_end_address(struct buddy_system *this){
    return this->alloc_end_address;
}



/**
 * 
 * @brief 设置实际用于动他分配的地址的结束地址
 * 
 * @param this 
 * @param alloc_end_address 
 */
static void  buddy_system_set_alloc_end_address(struct buddy_system *this,size_t alloc_end_address){
     this->alloc_end_address = alloc_end_address;
}



/**
 * @brief  设置伙伴系统地址偏移量
 * 
 * @param this 
 * @param offset 
 */
static void buddy_system_set_address_offset(struct buddy_system *this,size_t offset){
    this->address_offset = offset;
}



/**
 * @brief 获取伙伴系统地址偏移量
 * 
 * @param this 
 * @return size_t 
 */
static size_t buddy_system_get_address_offset(struct buddy_system *this){
    return this->address_offset;
}



/**
 * @brief 初始化伙伴系统的扩展锁
 * 
 * @param this 
 */
static void buddy_system_init_expand_lock(struct buddy_system *this){
    spin_lock_init(&this->expand_lock);
}
 


/**
 * @brief 加锁伙伴系统的扩展锁
 * 
 * @param this 
 */
static void buddy_system_lock_expand_lock(struct buddy_system *this){
    spin_lock(&this->expand_lock);
}



/**
 * @brief 解锁伙伴系统的扩展锁
 * 
 * @param this 
 */
static void buddy_system_unlock_expand_lock(struct buddy_system *this){
    spin_unlock(&this->expand_lock);
}






/**
 * @brief 设置伙伴系统管理的页表数量
 * 
 * @param this 
 * @param page_count 
 */
static void  buddy_system_set_page_count(struct buddy_system *this, size_t page_count){
    this->page_count = page_count;
}



/**
 * @brief 获取伙伴系统管理的页表数量
 * 
 * @param this 
 * @param page_count 
 */
static size_t buddy_system_get_page_count(struct buddy_system *this){
    return this->page_count;
}




/**
 * 
 * @brief 设置完成初始化的最大地址
 * @param this           
 * @param page_max_useful_index
 */
static void buddy_system_set_alloc_memory_max_address(struct buddy_system *this, size_t page_max_useful_index){
    this->alloc_memory_max_address = page_max_useful_index;
}



/**
 * 
 * @brief 获取完成初始化的最大地址
 *
 * @param this 
 * @return size_t 
 * 
 */

static size_t  buddy_system_get_alloc_memory_max_address(struct buddy_system *this){
   return this->alloc_memory_max_address;
}



/**
 * @brief 获取伙伴系统所管理的整块内存地址的空间描述
 * 
 * @param this 
 * @return struct single_memory_area* 
 */
static  struct single_memory_area* buddy_system_get_area(struct buddy_system *this){
    return this->area;
}



/**
 * @brief 设置伙伴系统所管理的整块内存地址的空间描述
 * 
 * @param this 
 * @return struct single_memory_area* 
 */
static void buddy_system_set_area(struct buddy_system *this, struct single_memory_area* area){
     this->area = area;
}



/**
 * @brief 
 * 
 * @param this 
 * @param number 
 * @return spinlock_t* 
 */
static spinlock_t* buddy_system_get_index_lock(struct buddy_system *this,int number){
    return &this->index_lock[number];
}








/**
 * @brief 确认地址是否属于当前伙伴系统，是返回1否返回0
 * 
 * @param this 
 * @param address 
 * @return int 
 */
static int buddy_system_verified_address(struct buddy_system *this ,void* address) {
    address += buddy_system_get_address_offset(this);
    if(buddy_system_get_alloc_start_address(this) <= (size_t)address && (size_t)address <= buddy_system_get_alloc_end_address(this)){
        return 1;
    }
    return 0;
}



/**
 * @brief 判断当前伙伴系统所在内存区域是否符合规则
 * 
 * @param this 
 * @param flag 
 * @return int 
 */
static inline int buddy_system_check_flag(struct buddy_system* this,unsigned int flag){
    return single_memory_area_check_flag(buddy_system_get_area(this),flag);
}



/**
 * @brief  根据页表数组的下标进行struct page的查找
 * 
 * @param this 
 * @param number 
 * @return struct page* 
 */
static inline struct page *buddy_system_get_page_by_number(struct buddy_system *this,size_t number){
    struct page * page_start = (struct page *)((size_t)buddy_system_get_start_address(this));  
    return &page_start[number];
}



/**
 * @brief 根据页表的物地址获取struct page。需要输入精确的地址进行查找
 *        
 * @param this 
 * @param address 
 * @return struct page* 
 */
static inline struct page *buddy_system_get_page_by_address(struct buddy_system *this,void* address){
    address = (void*)((size_t)address + buddy_system_get_address_offset(this));

    size_t offset = (size_t)address - buddy_system_get_start_address(this);
    size_t page_number = offset / (0x01 << CONFIG_PAGE_SHIFT );
    return buddy_system_get_page_by_number(this,page_number);
}




/**
 * @brief 根据页表的物地址获取struct page可以不对其
 *        
 * @param this 
 * @param address 
 * @return struct page* 
 */
static inline struct page *buddy_system_get_page_by_unalign_address(struct buddy_system *this,void* address){
    address = (void*)((size_t)address + buddy_system_get_address_offset(this));

    address =(void*)BUDDY_ALIGN_DOWN((size_t)address,(0x01 << CONFIG_PAGE_SHIFT ));
    
    struct page *page = buddy_system_get_page_by_address(this,address);
    
    if((page_get_flags(page)& PG_NHEAD)== PG_NHEAD ){
        return page->priv;//获取复用为存储头部地址的priv指针
    }
    return page;   
}




/**
 * @brief 将页表插入空闲链表，成功的话会自动修改flag.要求输入page前驱和后继都是NULL
 * 
 * @param this 
 * @param page 
 * @return int 
 */
static int __buddy_system_save_page(struct buddy_system *this,struct page *page)
{
    // if (page_get_page_address(page) < this->alloc_start_address || page_get_page_address(page) > this->alloc_end_address) {
    //     panic("Invalid page address: %p", page_get_page_address(page));
    // }

    int size = find_first_zero(~(page_get_count(page)));

    buddy_system_set_max_offset_size(this,size);
    
    spin_lock(buddy_system_get_index_lock(this,size));
    
    page_clean_flags(page,(PG_USED)); //清除使用中标识
    page_add_flags(page,(PG_FREE));   //设置为空闲

    if(this->index[size] == NULL){
        this->index[size] = page;
    } 
    else
    {
        page_set_next(page,this->index[size]);
        page_set_priv(this->index[size],page);
        this->index[size] = page;
    }
    spin_unlock(buddy_system_get_index_lock(this,size));
    return 0;
}




/**
 * @brief 通过log值从空闲链表中获取struct page结构体，并将其孤儿化，并且自动修改flag
 * 
 * @param this 
 * @param index 
 * @return struct page* 
 */
static struct page * __buddy_system_get_page_by_index(struct buddy_system *this,int index)
{
    if(this->index[index] == NULL)return NULL; //乐观检查
    struct page *page_to_return = NULL;

    spin_lock(buddy_system_get_index_lock(this,index));
    if(this->index[index] != NULL)
    { 
        pr_info("[__buddy_system_get_page_by_index] index[index]:%p\n",this->index[index]);
        page_to_return = this->index[index];                          //设置返回头节点 
        this->index[index] = page_get_next(page_to_return);           //头节点后移

        if(this->index[index] != NULL)
        {
            pr_info("[__buddy_system_get_page_by_index] set priv\n");
            page_set_priv(this->index[index],NULL);                       //设置头节点前驱节点为null
            pr_info("[__buddy_system_get_page_by_index] can write\n");
        }
  
        page_clean_flags(page_to_return,(PG_FREE)); //删除空闲标识
        page_add_flags(page_to_return,(PG_USED));   //此时在临界区设置返回结点flag以防止页合并时出错
    }
    spin_unlock(buddy_system_get_index_lock(this,index));    
    
    if(this->index[index] != NULL){
        page_set_priv(page_to_return,NULL);     //设置返回结点前驱为null
        page_set_next(page_to_return,NULL);     //设置返回结点后继节点为null        
    }
    pr_info("[__buddy_system_get_page_by_index] index[index]:%p\n",this->index[index]);
    pr_info("[__buddy_system_get_page_by_index]return :%p\n",page_to_return);
    return page_to_return;
}




/**
 * @brief 尝试将struct page孤儿化。前提是该页处于空闲链表中未被使用，否则返回null
 *        成功后会自动修改flag
 * 
 * @param this 
 * @param page 
 * @return struct page* 
 */
static struct page* __buddy_system_get_page_by_page(struct buddy_system *this,struct page* page)
{
    int index = find_first_zero(~(page_get_count(page))); //按照log获得大小

    if((page_get_flags(page)&(PG_BUDDY|PG_FREE|PG_LOCKED)) != (PG_BUDDY|PG_FREE|PG_LOCKED)) return NULL; //乐观检查如果非空闲则返回null
       
    spin_lock(buddy_system_get_index_lock(this,index));

    if((page_get_flags(page)&(PG_BUDDY|PG_FREE|PG_LOCKED)) != (PG_BUDDY|PG_FREE|PG_LOCKED)) { //获取锁后判断是否还空闲,如果非空闲则返回null
        spin_unlock(buddy_system_get_index_lock(this,index));
        return NULL;
    }

    if(this->index[index] == page)                           //如果在头部,则直接移除
    {
        //page = this->index[index];

        this->index[index] = page_get_next(page);
        if (this->index[index] != NULL) {
            page_set_priv(this->index[index],NULL);
        }
        else {
            this->index[index] = NULL;
        }

        page_clean_flags(page,(PG_FREE)); //删除空闲标识
        page_add_flags(page,(PG_USED));//标识为使用中
        
        spin_unlock(buddy_system_get_index_lock(this,index));
    }
    else                                                    //如果不在头部
    {
        struct page* priv = page_get_priv(page);
        struct page* next = page_get_next(page);
    
        if(priv != NULL)  page_set_next(priv,next);
        if(next != NULL)  page_set_priv(next,priv); 

        page_clean_flags(page,(PG_FREE)); //删除空闲标识 
        page_add_flags(page,(PG_USED)); //标识为使用中
        
        spin_unlock(buddy_system_get_index_lock(this,index));
    }
    
    page_set_priv(page,NULL);
    page_set_next(page,NULL);

    return page;
}  









/**
 * @brief use a useful memory area to init a buddy system. start address and memory size must align whith memory page size 
 *        构造函数，用于初始化伙伴系统
 * 
 * @param memory_space 
 * @param address_offset 如果实际的struct page区域被重新映射到新地址，而分配的是物理地址，则area所描述的地址逻辑上描述的应该为为映射后的地址，而address_offset应该设置为新地址和原地址间的偏移量，用于地址换算，它会自动返回物理地址。
 *                       而被实际用于分配的区域可以不被重新映射，但是memory_space的大小设置依然是完整的大小，buddy系统会自动计算出实际可用于分配的区域。
 * @return struct buddy_system* 
 */
int buddy_system_init(struct buddy_system * this,struct single_memory_area *memory_space,size_t address_offset) //传入地址和大小必须4k对其 
{
    
    memset(this,0,sizeof(struct buddy_system));

    //先初始化空闲链表以及锁
    for(int i =0;i<CONFIG_PHYS_ADDR_BITS;i++){
        this->index[i] = NULL;
         spin_lock_init(buddy_system_get_index_lock(this,i));
    }

    //先将起始地址对其
    size_t start_address = BUDDY_ALIGN_UP(((size_t)single_memory_area_get_start(memory_space)),(0x01 << CONFIG_PAGE_SHIFT ));
    
    //将内存区域大小进行对其获取实际可用大小
    size_t size          = BUDDY_ALIGN_DOWN( ((size_t)single_memory_area_get_size(memory_space)) - (start_address - ((size_t)single_memory_area_get_start(memory_space))) ,(0x01 << CONFIG_PAGE_SHIFT ));
    
    //计算实际分配出的页表数量
    size_t page_number   = size / (0x01 << CONFIG_PAGE_SHIFT ); 

    //获取头部所需大小,并按照页表大小进行对其
    size_t head_size     = BUDDY_ALIGN_UP(sizeof(struct page)*page_number,(0x01 << CONFIG_PAGE_SHIFT ));
    
    // pr_info("----------------------\n");
    // pr_info("buddy system init\n");
    // pr_info("print virtual memory space layout:\n\n");
    // pr_info("buddy_system struct address:%llx\n",this);
    // pr_info("alloc area:\n");
    // pr_info("start addrerss:%llx -->[ X X X | X X X X ]<-- end address:%llx\n",start_address,start_address+size);
    // pr_info("total size:%d kb (%d Mb) (%d Gb)\n",size/1024,size/1024/1024,size/1024/1024/1024);
    // pr_info("head size:%d kb (%d Mb)\n",head_size/1024,head_size/1024/1024);
    // pr_info("head has page number:%d\n",page_number);
    // pr_info("page size:%d kb\n",(0x01ULL << CONFIG_PAGE_SHIFT)/1024);
    // pr_info("----------------------\n\n");

    pr_info("----------------------\n");
    pr_info("buddy system init\n");
    pr_info("print virtual memory space layout:\n\n");
    pr_info("buddy_system struct address: %p\n", (void *)this);
    pr_info("alloc area:\n");
    pr_info("start address: 0x%016zx -->[ X X X | X X X X ]<-- end address: 0x%016zx\n", 
            start_address, start_address + size);
    pr_info("total size: %zu kb (%zu Mb) (%zu Gb)\n", 
            size / 1024, 
            size / 1024 / 1024, 
            size / 1024 / 1024 / 1024);
    pr_info("head size: %zu kb (%zu Mb)\n", 
            head_size / 1024, 
            head_size / 1024 / 1024);       
    pr_info("head has page number: %zu\n", page_number);
    pr_info("page size: %lu kb\n", (1UL << CONFIG_PAGE_SHIFT) / 1024);
    pr_info("----------------------\n\n");

    buddy_system_set_area(this,memory_space);//设置伙伴系统所使用的内存区域描述
    
    buddy_system_set_start_address(this,start_address);//设置struct page最大可用的索引 
   
    buddy_system_set_page_count(this,page_number); //设置可分配的page总数量
    
    buddy_system_set_alloc_memory_max_address(this,start_address + head_size);//获取完成初始化的最大地址
   
    buddy_system_set_alloc_end_address(this,start_address + size); //设置被实际用于动态分配的地址的结束地址
    
    buddy_system_init_expand_lock(this); //初始化扩展锁

    buddy_system_set_alloc_start_address(this,start_address + head_size); //设置实际用于动态分配的地址的起始地址

    buddy_system_set_address_offset(this,address_offset); //设置地址偏移量

    buddy_system_set_max_offset_size(this,0); //初始化最大分配大小为0

    memory_auto_mmap_init(buddy_system_get_struct_page_mmap(this),(void*)start_address,(void*)(start_address + head_size),128*1024); //初始化struct page区域的动态拓展器

    memory_auto_mmap_init(buddy_system_get_alloc_mmap(this),(void*)(start_address + head_size - address_offset ),(void*)(start_address + size - address_offset),1*1024*1024*1024); //初始化分配区域的动态拓展器

    struct page *head_page = buddy_system_get_page_by_number(this,0);

    pr_info("init page for page area manage:\n");
    pr_info("head page count:%zu size:%zu kb(%zu Mb)\n",
            head_size / (1UL << CONFIG_PAGE_SHIFT),
            (head_size / (1UL << CONFIG_PAGE_SHIFT)) * sizeof(struct page) / 1024,
            (head_size / (1UL << CONFIG_PAGE_SHIFT)) * sizeof(struct page) / 1024 / 1024); 
    pr_info("\n");



    memory_auto_mmap_extern(buddy_system_get_struct_page_mmap(this),(void*)((size_t)head_page + (head_size / (0x01 << CONFIG_PAGE_SHIFT)) * sizeof(struct page))); //预先拓展struct page所在区域
    
    for(size_t i = 0 ; i < (head_size/(0x01 << CONFIG_PAGE_SHIFT)) ; i++ ){  //初始化头部页表
        page_init(&head_page[i]);                                            //清空所有信息
        page_add_flags(&head_page[i], (PG_BUDDY|PG_LOCKED|PG_USED));         //统一设置伙伴系统flag 和锁 flag 
        page_set_page_address(&head_page[i],(void*)(start_address + (0x01 << CONFIG_PAGE_SHIFT)*i)); //此处无需减去偏移量因为它就是代表自身地址
        page_set_buddy_system(&head_page[i],this);
        page_set_buddy_alloc_page(&head_page[i],NULL);
        page_set_count(&head_page[i],1);
    }

    return 0;
}




/**
 * @brief split page be harf size
 * 
 * @param this 
 * @param page 
 * @return int 
 */
static int __buddy_system_split(struct buddy_system * this,struct page *page) //将page分割为伙伴并存储后一个page。要求传入的page为孤儿
{
    size_t second_page_start = (size_t)page_get_page_address(page);//获取当前页所在地址
    size_t page_size = page_get_count(page);                       //获取页大小
    second_page_start = second_page_start + (page_size >> 1) * (0x01 << CONFIG_PAGE_SHIFT);    //将头部地址移动到中部
    struct page *buddy_page = buddy_system_get_page_by_address(this,(void*)second_page_start); //获取兄弟的页表
    page_set_count(buddy_page,page_size >> 1);                                    //兄弟页表设置大小
    page_set_count(page      ,page_size >> 1);                                    //当前页表设置大小
    __buddy_system_save_page(this,buddy_page);                                    //将兄弟添加到空闲链表，它会自动设置flag
    return 0;
}





/**
 * @brief 通过分配大小的log值执行分配
 * 
 * @param this 
 * @param offset 
 * @return struct page* 
 */
static struct page* __buddy_system_alloc_by_offset(struct buddy_system * this,size_t offset) //伙伴系统申请页，根据页数量的log值
{    
    if(offset > buddy_system_get_max_offset_size(this)){
        pr_info("[__buddy_system_alloc_by_offset] request size is over: request offset:%ld max offset:%d \n",offset,buddy_system_get_max_offset_size(this));
        return NULL;                                      //如果请求已经大于最大小则返回null
    }

    pr_info("[__buddy_system_alloc_by_offset] alloc offset:%d\n",offset);
    
    struct page * page =  __buddy_system_get_page_by_index(this,offset); //先尝试获取当前大小的页
    
    if(page == NULL){   //如果当前页不存在，则向上申请
        page =  __buddy_system_alloc_by_offset(this,offset + 1); //获取一个更大的块 
        
        if(page != NULL) {
            pr_info("[__buddy_system_alloc_by_offset] use __buddy_system_split page: %p\n",page);
            __buddy_system_split(this,page);  //如果找到了页则执行分割
        }
    }
    
    pr_info("[__buddy_system_alloc_by_offset] find page:%p\n",page);
    
    return page;
}









/**
 * @brief 将当前页表和兄弟页表合并
 * 
 * @param this 
 * @param page 
 * @return struct page* 
 */
static struct page*__buddy_system_merge_buddy_page(struct buddy_system * this,struct page* page) //合并兄弟，要求传入页为孤儿
{
    
    size_t start_address = (size_t)page_get_page_address(page);                             //获取当前的页的地址
    size_t page_size     = page_get_count(page)*( 0x01 << CONFIG_PAGE_SHIFT); //获取当前页大小

    //并计算出兄弟地址
    size_t buddy_page_address = start_address ^ page_size;
    
    //如果伙伴页的地址小于当前分配区域头部或大于尾部,则不存在伙伴页表
    if(buddy_page_address < buddy_system_get_alloc_start_address(this) || buddy_system_get_alloc_end_address(this) < buddy_page_address) {
        return NULL;
    }
 
    //获取兄弟的页表描述符
    struct page* buddy_page = buddy_system_get_page_by_address(this,(void*)buddy_page_address); 
    if(page_get_count(page) != page_get_count(buddy_page)){ //如果两页表大小不同，则无法合并
        return NULL;
    }

    //尝试对兄弟孤儿化,如果兄弟存在则要么在空闲链表中,要么使用中，如果在空闲链表中则返回页表，否则返回null
    buddy_page = __buddy_system_get_page_by_page(this,buddy_page);  
    if(buddy_page == NULL){                                       //孤儿化失败，返回null
        return NULL;
    }

    //执行页表合并
    if(page < buddy_page) //如果当前页表地址所在地址小于兄弟结点，则返回当前结点
    {
        page_clean_flags(page,(PG_FREE | PG_USED));                 //清理兄弟结点flag的空闲标识变为未使用的无效状态
        size_t block_count = (page_get_count(page) << 1);      //获取合并后的页表大小
        page_set_count(buddy_page,0);                         //兄弟的大小置0
        page_set_count(page,block_count);
        return page;                                        
    }
    else                 //如果当前页表地址所在地址大于兄弟结点
    {
        page_clean_flags(page,(PG_FREE | PG_USED));       //清空当前结点flag的空闲标识变为未使用的无效状态
        size_t block_count = (page_get_count(page) << 1); //获取合并后的页表大小
        page_set_count(page,0);                           //当前的页表的大小置0
        page_set_count(buddy_page,block_count);           //兄弟结点配置大小
        return buddy_page;
    }
}



/**
 * @brief 循环合并页表
 *  
 * @param this 
 * @param page 
 * @return struct page* 
 */
static struct page* buddy_system_merge_buddy_page(struct buddy_system * this,struct page* page){
    struct page* buddy = page;
    while(1)
    {
        struct page* a = __buddy_system_merge_buddy_page(this,buddy); //合并获得兄弟
        if(a == NULL){                                  //合并失败则返回上一次合并结点
            return buddy;
        }  
        buddy = a;
    }
}



/**
 * @brief 测试用函数
 * 
 * @param this 
 */
static void __buddy_system_page_print(struct buddy_system * this)
{
    pr_info("buddy system :0x%zx:\n",(size_t)this);
    for(size_t i =0;i<= this->max_offset_size ;i++)
    {
        struct  page *p = this->index[i];
        if(p!= NULL){
           pr_info("size:%ld\n",i);            
        }
        while (p != NULL){
            pr_info("page start:%p size:%ld\n",page_get_page_address(p),page_get_count(p));    
            p = p->next;
        }
    }
    pr_info("max offset:%d\n",this->max_offset_size);
    pr_info("show successful\n=================\n\n");
}



/**
 * @brief 释放页表
 * 
 * @param this 
 * @param page 
 * @return int 
 */
static int buddy_system_page_free(struct buddy_system * this,struct page* page) 
{
    pr_info("free page address:%llx  size:%ld\n",(long long unsigned int)page,page_get_count(page));
    struct page* free_page = buddy_system_merge_buddy_page(this,page);
    pr_info("merge page address:%llx  size:%ld\n",(long long unsigned int)page,page_get_count(page));
    __buddy_system_save_page(this,free_page);      
    __buddy_system_page_print(this);
     
    return 0;
}




/**
 * @brief 裁剪出申请大小的页表，并将裁剪的部分归还到伙伴系统.要求传入的offset小于用于切分的页表。且传入页表为孤儿且原属于该伙伴系统,从尾部切割，上层切割函数需要处理地址对其，要求count为2^n大小
 * 
 * @param this 
 * @param offset 
 * @return int
 */

static struct page*  __buddy_system_split_page_by_count(struct buddy_system * this,struct page* page,size_t count) //裁剪页表大小
{
    size_t page_count = page_get_count(page);
    //如果页表大小过小，则拒绝切割   
    if(page_count <= count){
        return NULL;
    }
    //计算出第二块表的起始地址,采用基地址加偏移量
    void* second_page_address =(void*)(((page_count - count) * (0x01 << CONFIG_PAGE_SHIFT)) + (size_t)page_get_page_address(page));
    
    //获取第二块页表
    struct page* second_page = buddy_system_get_page_by_address(this,second_page_address);

    //配置当前页表大小
    page_set_count(page,page_count - count);

    //更新第二块页表大小
    page_add_flags(second_page,PG_USED); //因为此时的页表一定是未使用的页表，因此需要配置标志位，用于归还
    page_set_count(second_page,count);

    return second_page;
}



/**
 * @brief 归还大小不规则的页表。当flag为0时,则是需要页表靠右侧对其。当flag为1时，要求靠左侧对其
 * 
 * @param this 
 * @param page 
 * @param flag 
 * @return int 
 */
static int __buddy_system_save_untoward_page(struct buddy_system * this,struct page* page, int flag)
{
    while (1)
    {
        size_t page_count = page_get_count(page); //先获取页表大小
        size_t split_size;

        if(flag == 0)                                               //如果是从右侧裁剪得到的页表，则从大往小开始裁剪 
            split_size = keep_only_leftmost_one_size_t(page_count); //向下对其到最大的2^n                  
        else                                                        //从小往大执行归还
            split_size = keep_only_rightmost_one_size_t(page_count);//向下对其到最小的2^n             
        
        if(page_count == split_size)                                //已经对其了就直接归还
            return buddy_system_page_free(this,page);              
        
        struct page* second_page =  __buddy_system_split_page_by_count(this,page,split_size);    //只归还后方
        
        if(second_page != NULL) {                                              
            if(buddy_system_page_free(this,second_page) != 0)
                return -1;
        }
    }

    return 0;    
}




/**
 * @brief 为伙伴系统添加一段可用内存，要求传入地址和大小必须和页表大小对其，并且处于已调用范围内，
 *        其struct page区域必须已经完成初始化.该函数会将内存进行分割并添加到伙伴系统的空闲链表中
 *        它可以用于从历史分配的一段内存中回收其中的一部分内存。比如可以用于slab分配器的内存回收
 *         
 * 
 * @param this 
 * @param start 
 * @param size 
 * @return int 
 */
int __buddy_system_add_memory(struct buddy_system * this,size_t start,size_t size) 
{


    struct single_memory_area area; //使用一个临时的内存区域描述来进行分割和添加到伙伴系统的空闲链表中
    single_memory_area_init(&area);
    single_memory_area_set_start(&area,(void*)(start));
    single_memory_area_set_size(&area , size);
    single_memory_area_set_flag(&area ,0);

    struct single_memory_area new;  
    single_memory_area_init(&new);
    while (single_memory_area_get_size(&area) >=  (0x01 << CONFIG_PAGE_SHIFT))
    {
        single_memory_area_buddy_system_init_split_buddy(&area,&new);                    //将内存进行分割
        
        
        if(single_memory_area_get_size(&new) < (0x01 << CONFIG_PAGE_SHIFT))
        {
            break;
        }//如果甚于内存过小凑不足1页则丢弃    
        
        struct page *this_page = buddy_system_get_page_by_address(this,single_memory_area_get_start(&new)); //获取分割后的内存所在page

        page_set_count(this_page,single_memory_area_get_size(&new)/(0x01 << CONFIG_PAGE_SHIFT));      //配置page的大小
                //(void *)this_page, 
                //page_get_page_address(this_page), 
                //page_get_count(this_page));

        buddy_system_page_free(this,this_page);                                                    //添加到空闲链表
    }


    single_memory_area_release(&area);
    single_memory_area_release(&new);
    return 0;
}



static void __buddy_system_page_print(struct buddy_system * this);

/**
 * @brief 拓展伙伴系统内存区域
 * 
 * @param this 
 * @param expend_size 
 * @return int 
 */
int buddy_system_expend(struct buddy_system * this,size_t expend_size)
{    
    expend_size = BUDDY_ALIGN_UP(expend_size,(0x01ULL << CONFIG_PAGE_SHIFT ));  //先对齐需要增加的大小

    if(expend_size + buddy_system_get_alloc_memory_max_address(this) > buddy_system_get_alloc_end_address(this)){  //检查是否超过伙伴系统的管理范围
        return -1;
    }
    
    pr_info("buddy_system_expend:\n expend size:%ld kb\n",expend_size/1024);

    buddy_system_lock_expand_lock(this);

    size_t expend_start_address = buddy_system_get_alloc_memory_max_address(this);  //记录本次扩展的起始地址,是一个逻辑上的虚拟地址
    size_t page_number = expend_size / (0x01 << CONFIG_PAGE_SHIFT );                //计算需要增加的页表数量

    struct page *init_page_start = buddy_system_get_page_by_address(this,(void*)expend_start_address);
    
    void* new_page_address = init_page_start + sizeof(struct page)*page_number; //计算新增页表的结束地址
    
    memory_auto_mmap_extern(buddy_system_get_struct_page_mmap(this),(void*)new_page_address); //预先拓展struct page所在区域以容纳新增的页表

    memory_auto_mmap_extern(buddy_system_get_alloc_mmap(this),(void*)(expend_start_address + expend_size - buddy_system_get_address_offset(this))); //预先拓展分配区域以容纳新增的内存

    for(size_t i = 0 ; i < page_number ; i++ ){  //初始化新增的页表
        page_init(&init_page_start[i]);                                    //清空所有信息
        page_add_flags(&init_page_start[i], (PG_BUDDY|PG_LOCKED));         //统一设置伙伴系统flag 和锁 flag 
        page_set_page_address(&init_page_start[i],(void*)(expend_start_address + (0x01 << CONFIG_PAGE_SHIFT)*i));
        page_set_buddy_system(&init_page_start[i],this);
        page_set_buddy_alloc_page(&init_page_start[i],NULL);
        page_set_offset(&init_page_start[i],buddy_system_get_address_offset(this));
    }

    buddy_system_set_alloc_memory_max_address(this,expend_start_address + expend_size); //更新完成初始化的最大地址

    __buddy_system_add_memory(this,expend_start_address,expend_size); //将新增的内存添加到伙伴系统中
    
    buddy_system_unlock_expand_lock(this);

    pr_info("show buddy status:\n");
    pr_info("============\n");
    __buddy_system_page_print(this);
    
    return 0;
}




/**
 * @brief 按照申请的实际大小分配出页表
 * 
 * @param this 
 * @param size 
 * @return struct page* 
 */
static struct page* buddy_system_alloc_by_count(struct buddy_system * this,size_t count,gfp_t flag) 
{
    pr_info("alloc page count:%zu\n",count);

    size_t alloc_count = keep_only_leftmost_one_size_t(count); //向下2^n的最大值对其
    if(alloc_count != count){                                  //如果大小不同则向上对其
        alloc_count = alloc_count * 2;
    }
  
    int offset = find_last_set_bit(alloc_count); //获取需要分配的页表的log值
    pr_info("alloc page count:%zu alloc_count:%zu offset:%d\n",count,alloc_count,offset);


    //先标准分配2^n大小页表
    struct page* page = __buddy_system_alloc_by_offset(this,offset); 
    if(page == NULL)
    {   
        buddy_system_expend(this,alloc_count * (0x01 << CONFIG_PAGE_SHIFT) * CONFIG_EXTERN_MAGNIFICATON); //如果没有找到则尝试扩展伙伴系统
        pr_info("buddy system expend success\n");
        
        page = __buddy_system_alloc_by_offset(this,offset); //扩展后再次尝试分配

        if(page == NULL){ //如果还是没有找到则返回null
            pr_info("can not alloc page show date us\n");
            return NULL;
        }
    }


    pr_info("alloc page:%p\n",page_get_page_address(page));
    
    //如果实际分配大小不是直接对应
    if(alloc_count != count)
    {
        //计算尾部无法使用的页表大小
        size_t split_size = alloc_count - count; 
        //裁剪出尾部
        struct page* tail_page = __buddy_system_split_page_by_count(this,page,split_size); 
        __buddy_system_save_untoward_page(this,tail_page,0); //尾部对其模式归还不规则大小页表
    
    }

    if((flag & ___GFP_COMP) == ___GFP_COMP){
        int page_count = page_get_count(page);
        page_set_be_head(page);               //设置为复合页的头部
        for(int i = 1;i < page_count ;i++){
            page_head_add_son(page,&page[i]);
        }
    }

    void* addr = page_get_page_address(page);
    pr_info("alloc: addr=%p, page=%p, page->addr=%p\n", addr, page, page_get_page_address(page));
       __buddy_system_page_print(this);
    return page;
}





/**
 * @brief 按照申请的实际大小分释放页表
 * 
 * @param this 
 * @param size 
 * @return int
 */
static int buddy_system_free_by_count(struct buddy_system * this,struct page* page,size_t count) 
{
    size_t actual_count = page_get_count(page);

    if(actual_count != count) {
        pr_err("free page count size err: requested %zu, but page has %zu\n",count,actual_count);
        return -1;
    }
    else {
        pr_err("free page count size err: requested %zu",actual_count);
    }

    if((page_get_flags(page) & PG_HEAD) == PG_HEAD){ //如果它是一个带子的头部页表
//        pr_info("\n\n <==========>page is  PG_HEAD\n\n");
        page_head_release_son(page);
    }

    __buddy_system_save_untoward_page(this,page,1);

    __buddy_system_page_print(this);

    return 0;
}



/**
 * @brief buddy system delete function
 * 
 * @param this 
 * @return int 
 */

static int buddy_system_release(struct buddy_system * this)
{

    size_t alloc_end_address = buddy_system_get_alloc_memory_max_address(this); 
    struct page* release_page_end = buddy_system_get_page_by_address(this,alloc_end_address);
    struct page* page_start    = buddy_system_get_start_address(this);
    while (page_start != release_page_end){
        page_release(page_start);
        page_start++;
    }
    
    memory_auto_mmap_release(buddy_system_get_struct_page_mmap(this));
    
    memory_auto_mmap_release(buddy_system_get_alloc_mmap(this));

    memset(this,0,sizeof(struct buddy_system));
    
    return 0;
}



#endif 
