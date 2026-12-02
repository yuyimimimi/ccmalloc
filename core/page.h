
#ifndef _MM_TYPES_H
#define _MM_TYPES_H

#include <stdint.h>
#include <stddef.h>
#include <string.h>


/**
 * 宏定义用于 struct page 的 flags 字段  
 * * 使用 (1UL << N) 的形式定义，N 为从 0 开始的位索引。
 * 目前使用了 0 到 21 共 22 位，还剩余大量空间 (unsigned long 至少 32 位，常见 64 位)。
 */


#define PG_USED                     (1UL << 0)  /* 页面被分配并使用中 */
#define PG_BUDDY                    (1UL << 1)  /* 页面是伙伴系统直属的 (直属分配) */

#define PG_FREE                     (1UL << 3)  /* 页面当前在空闲链表中 */

#define PG_HEAD                     (1UL << 5)  /* 页面是块的起始页 (存储 block_count) */
#define PG_NHEAD                    (1UL << 6) /* 页面作为头部的页表的子页*/

#define PG_THP                      (1UL << 7)  /* 页面是透明大页的头部 */
#define PG_THP_SUB                  (1UL << 8)  /* 页面是透明大页的子页 */
#define PG_THP_SPLIT_PENDING        (1UL << 9)  /* 大页正在等待分割 */
#define PG_THP_MERGE_PENDING        (1UL << 10)  /* 大页正在等待合并 */
#define PG_SLAB                     (1UL << 11) /* 页面属于 Slab 分配器 */
#define PG_FILE                     (1UL << 12) /* 页面作为文件缓存/映射 */
#define PG_ANON                     (1UL << 13) /* 页面是匿名页 (无文件关联) */
#define PG_DEVICE                   (1UL << 14) /* 页面映射到设备内存 */
#define PG_LOCKED                   (1UL << 15) /* 页面已被锁定 (不可换出/移动) */
#define PG_DIRTY                    (1UL << 16) /* 页面内容已被修改 (待写回磁盘) */
#define PG_WRITEBACK                (1UL << 17) /* 页面内容正在被写回磁盘 */
#define PG_EVICTABLE                (1UL << 18) /* 页面可被换出回收 */
#define PG_ARCHIVE                  (1UL << 19) /* 页面内容已被归档 (不需要写回) */
#define PG_HWPOISON                 (1UL << 20) /* 硬件报告页面损坏 */


struct buddy_system;
struct page 
{
    unsigned long flags;		            
    size_t order;                //指向的内存块占用的内存块大小，为0表示非使用中。标识4kb的倍数。仅在透明大页模式下允许非2^n大小
    void*  page_address;         //指向的地址 
    size_t offset;
    struct buddy_system *buddy_system;  
    union 
    {
        struct {        
            struct page *buddy_alloc_page;     // 指向对应伙伴系统的直属的struct_page，如果该内存块是直接属于当前的伙伴系统，则为null，如果既然属于当前伙伴系统但是空间来自于其它伙伴系统则指向其父亲，非null的都是二手内存
        };
    };
    struct page *priv;                //伙伴系统的空闲链表前后指针且只在空闲链表中复用，分配出的页表如果需要绑定覆盖的子页表，可以复用它们。next复用为构建子的单向链表，priv复用为指向头部
    struct page *next;                 
};



/**
 * @brief 初始化函数
 * 
 * @param this 
 * @return int 
 */
static inline int page_init(struct page *this) {
    memset(this, 0, sizeof(struct page));
    this->priv = NULL;
    this->next = NULL;
    return 0;
}



/**
 * @brief 获取flag
 * 
 * @param this 
 * @return unsigned long 
 */
static inline unsigned long page_get_flags(const struct page *this) {
    return this->flags;
}



/**
 * @brief 添加flag
 * 
 * @param this 
 * @return unsigned long 
 */
static inline void page_add_flags(struct page *this, unsigned long flags) {
    this->flags |= flags;
}



/**
 * @brief 清除flag
 * 
 * @param this 
 * @return unsigned long 
 */
static inline void page_clean_flags(struct page *this, unsigned long flags) {
    this->flags &= (~flags);
}



/**
 * @brief 读取占用页数量
 * 
 * @param this 
 * @return unsigned long 
 */
static inline size_t page_get_count(const struct page *this) {
    return this->order;
}



/**
 * @brief 设置占用页数量
 * 
 * @param this 
 * @return unsigned long 
 */
static inline void page_set_count(struct page *this, size_t order) {
    this->order = order;
}




/**
 * @brief 获取页表起始地址
 * 
 * @param this 
 * @return unsigned long 
 */
static inline void* page_get_page_address(const struct page *this) {
    return this->page_address - this->offset;
}



/**
 * @brief 设置页表的地址偏移
 * 
 * @param this 
 * @param offset 
 */
static inline void page_set_offset(struct page *this,size_t offset){
    this->offset = offset;
}


/**
 * @brief 获取页表的地址偏移
 * 
 * @param this 
 * @return size_t 
 */
static inline size_t page_get_offset(const struct page *this){
    return this->offset;
}

/**
 * @brief 设置页表起始地址
 * 
 * @param this 
 * @return unsigned long 
 */
static inline void page_set_page_address(struct page *this, void *page_address) {
    this->page_address = page_address;
}




/**
 * @brief 获取引用的物理页所在页表，只服务于伙伴系统页表
 * 
 * @param this 
 * @return struct page* 
 */
static inline struct page* page_get_buddy_alloc_page(const struct page *this) {
    return this->buddy_alloc_page;
}


/**
 * @brief 设置引用的物理页所在页表，只服务于伙伴系统页表
 * 
 * @param this 
 * @return struct page* 
 */
static inline void page_set_buddy_alloc_page(struct page *this, struct page *buddy_alloc_page) {
    this->buddy_alloc_page = buddy_alloc_page;
}


/**
 * @brief 获取页表所属伙伴系统
 * 
 * @param this 
 * @return unsigned long 
 */
static inline struct buddy_system* page_get_buddy_system(const struct page *this) {
    return this->buddy_system;
}



/**
 * @brief 设置页表所属伙伴系统
 * 
 * @param this 
 * @return unsigned long 
 */
static inline void page_set_buddy_system(struct page *this, struct buddy_system *buddy_system) {
    this->buddy_system = buddy_system;
}


/**
 * @brief 获取priv指针（伙伴系统空闲链表前指针）
 * 
 * @param this 
 * @return struct page* 
 */
static inline struct page* page_get_priv(const struct page *this) {
    return this->priv;
}



/**
 * @brief 设置priv指针（伙伴系统空闲链表前指针）
 * 
 * @param this 
 * @param priv 
 */
static inline void page_set_priv(struct page *this, struct page *priv) {
    this->priv = priv;
}



/**
 * @brief 获取next指针（伙伴系统空闲链表后指针）
 * 
 * @param this 
 * @return struct page* 
 */
static inline struct page* page_get_next(const struct page *this) {
    return this->next;
}



/**
 * @brief 设置next指针（伙伴系统空闲链表后指针）
 * 
 * @param this 
 * @param next 
 */
static inline void page_set_next(struct page *this, struct page *next) {
    this->next = next;
}



/**
 * @brief 将页表设置为头部。该函数必须由伙伴系统调用
 * 
 * @param this 
 * @return int 
 */
static inline int page_set_be_head(struct page *this)
{
    page_add_flags(this,PG_HEAD);
    this->next = NULL;
    return 0;
}



/**
 * @brief 为头部页表绑定子页面。该函数必须由伙伴系统调用，用于转交子的所有权
 *  
 * @param this 
 * @param son 
 * @return int 
 */
static inline int page_head_add_son(struct page *this,struct page *son)
{

    son->priv = this;

    son->next = this->next;
    this->next = son;
    
    page_add_flags(son,PG_NHEAD);

    return 0;
}



/**
 * @brief 取消页表头部并归还子页面。该函数必须由伙伴系统调用，用归还所有权
 * 
 * @param this 
 * @return int 
 */
static inline int page_head_release_son(struct page *this)
{
    page_clean_flags(this,PG_HEAD);

    struct page *son = this->next;
    while(son != NULL)
    {
        this->priv = NULL;
        page_clean_flags(this,PG_NHEAD);
        struct page *p = son;
        son = son->next;
        p->next = NULL;
    }
    this->next = NULL;
    return 0;
}



/**
 * @brief 析构函数
 * 
 * @param this 
 * @return int 
 */
static inline int page_release(struct page *this) {
    memset(this, 0, sizeof(struct page));
    return 0;
}


#endif
