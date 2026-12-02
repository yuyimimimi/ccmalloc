#ifndef  MERMORY_AUTO_MMAP_H
#define  MERMORY_AUTO_MMAP_H

#include "../port/spinlock.h"
#include <sys/mman.h>


#define ALIGN_UP(addr,size) (((unsigned long)(addr) + (size - 1)) & ~(size - 1))


/**
 * 改结构体用于动态拓展内存，从start到top为可用内存空间
 * 
 */
struct memory_auto_mmap{
    void* start_address;
    spinlock_t lock;
    void* start; 
    void* end;
    size_t extern_size; //每次拓展的大小
};



/**
 * @brief 设置内存映射器的起始物理/逻辑基地址
 * * @param this 指向 memory_auto_mmap 结构体
 * @param start_address 起始基地址
 */
static inline void memory_auto_mmap_set_start_address(struct memory_auto_mmap* this, void* start_address) {
    this->start_address = start_address;
}



/**
 * @brief 获取内存映射器的起始物理/逻辑基地址
 * * @param this 指向 memory_auto_mmap 结构体
 * @return void* 起始基地址
 */
static inline void* memory_auto_mmap_get_start_address(struct memory_auto_mmap* this) {
    return this->start_address;
}



/**
 * @brief 设置当前已经完成 mmap 映射的水位线（当前可用空间的末尾）
 * * @param this 指向 memory_auto_mmap 结构体
 * @param start 当前已映射到的地址边界
 */
static inline void memory_auto_mmap_set_start(struct memory_auto_mmap* this, void* start) {
    this->start = start;
}



/**
 * @brief 获取当前已经完成 mmap 映射的水位线地址
 * * @param this 指向 memory_auto_mmap 结构体
 * @return void* 当前已映射边界
 */
static inline void* memory_auto_mmap_get_start(struct memory_auto_mmap* this) {
    return this->start;
}



/**
 * @brief 设置内存映射器允许拓展的最大物理上限地址
 * * @param this 指向 memory_auto_mmap 结构体
 * @param end 终止地址
 */
static inline void memory_auto_mmap_set_end(struct memory_auto_mmap* this, void* end) {
    this->end = end;
}



/**
 * @brief 获取内存映射器允许拓展的最大物理上限地址
 * * @param this 指向 memory_auto_mmap 结构体
 * @return void* 终止地址
 */
static inline void* memory_auto_mmap_get_end(struct memory_auto_mmap* this) {
    return this->end;
}



/**
 * @brief 设置每次动态拓展时申请的步进大小（Block Size）
 * * @param this 指向 memory_auto_mmap 结构体
 * @param extern_size 步进大小（字节）
 */
static inline void memory_auto_mmap_set_extern_size(struct memory_auto_mmap* this, size_t extern_size) {
    this->extern_size = extern_size;
}



/**
 * @brief 获取每次动态拓展时申请的步进大小
 * * @param this 指向 memory_auto_mmap 结构体
 * @return size_t 步进大小
 */
static inline size_t memory_auto_mmap_get_extern_size(struct memory_auto_mmap* this) {
    return this->extern_size;
}



/**
 * @brief 初始化拓展器的自旋锁
 * * @param this 指向 memory_auto_mmap 结构体
 */
static inline void memory_auto_mmap_lock_init(struct memory_auto_mmap* this) {
    spin_lock_init(&this->lock);
}



/**
 * @brief 获取拓展器的互斥锁操作
 * * @param this 指向 memory_auto_mmap 结构体
 */
static inline void memory_auto_mmap_lock(struct memory_auto_mmap* this) {
    spin_lock(&this->lock);
}



/**
 * @brief 释放拓展器的互斥锁操作
 * * @param this 指向 memory_auto_mmap 结构体
 */
static inline void memory_auto_mmap_unlock(struct memory_auto_mmap* this) {
    spin_unlock(&this->lock);
}



/**
 * @brief 初始化内存自动映射器
 * * 该函数负责设置映射器的基础参数，并处理起始地址的对齐问题。
 * 如果传入的起始地址不是 extern_size 的整数倍，会先映射这部分差额内存。
 * * @param this         指向 memory_auto_mmap 结构体的指针
 * @param start        虚拟地址空间的起始地址
 * @param end          虚拟地址空间的结束地址（硬上限）
 * @param extern_size  每次动态扩展的步进大小（Block Size）
 * * @return int         成功返回 0，失败（如 mmap 失败）返回 -1
 */
int memory_auto_mmap_init(struct memory_auto_mmap* this, void* start, void* end, size_t extern_size)
{
    // 1. 初始化基础配置
    // 注意：如果是按照之前的建议，这里可以先执行 memset(this, 0, sizeof(*this));
    memory_auto_mmap_lock_init(this);
    
    pr_info("memory_auto_mmap_init:\n"); 
    pr_info("start address:%p -->[XXXXXXXX]<-- end address:%p\n", start, end);
    pr_info("extern size:%zu kb(%zu Mb)\n", extern_size / 1024, extern_size / 1024 / 1024);

    // 使用 Set 函数初始化成员
    memory_auto_mmap_set_start_address(this, start);
    memory_auto_mmap_set_start(this, start);
    memory_auto_mmap_set_end(this, end);
    memory_auto_mmap_set_extern_size(this, extern_size);

    // 计算对齐
    void* new_start = (void*)ALIGN_UP((unsigned long)start, (unsigned long)extern_size);
    size_t mmap_size = (unsigned long)new_start - (unsigned long)start;

    if (mmap_size != 0)
    { 
        // 映射起始不对齐的部分
        void* flag = mmap(memory_auto_mmap_get_start(this), mmap_size, 
                          PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
        
        if (flag == MAP_FAILED) {
            pr_err("memory_auto_mmap_init failed\n");
            return -1;
        }
        
        // 更新水位线
        memory_auto_mmap_set_start(this, new_start);
        pr_info("update start at:%p\n", memory_auto_mmap_get_start(this));
    }
    pr_info("\n");

    return 0;
}




/**
 * @brief 动态扩展内存映射到指定目标地址
 * * 当程序访问超出当前已映射范围的地址时调用此函数。
 * 函数会按 extern_size 的步进大小，循环调用 mmap 补齐物理映射。
 * * @param this     指向 memory_auto_mmap 结构体的指针
 * @param address  需要访问的目标地址
 * * @return int     成功扩展或无需扩展返回 0，失败返回 -1
 */
int memory_auto_mmap_extern(struct memory_auto_mmap* this, void* address) // 拓展到指定地址
{
    memory_auto_mmap_lock(this);

    // 使用 Get 函数判断
    if (memory_auto_mmap_get_start(this) >= address) {
        memory_auto_mmap_unlock(this);
        return -1; // 不需要拓展
    }

    size_t extern_size = memory_auto_mmap_get_extern_size(this);
    void* new_start = (void*)ALIGN_UP((unsigned long)address, (unsigned long)extern_size);

    pr_info("memory_auto_mmap_extern: \n current start address:%p \
             extern to address:%p, \
             extern size:%zu kb, \
             will extern size:%zu kb\n",
             memory_auto_mmap_get_start(this),
             new_start,
             extern_size / 1024,
             ((unsigned long)new_start - (unsigned long)memory_auto_mmap_get_start(this)) / 1024
             );

    // 计算需要拓展的次数
    size_t mmap_times = ((unsigned long)new_start - (unsigned long)memory_auto_mmap_get_start(this)) / extern_size; 
    pr_info("memory_auto_mmap_extern need extern times:%zu\n", mmap_times);
    pr_info("\n");

    for (size_t i = 0; i < mmap_times; i++)
    {
        // 基于当前已映射的 start 地址进行计算
        void* addr = (void*)((unsigned long)memory_auto_mmap_get_start(this) + i * extern_size);
        void* flag = mmap(addr, extern_size, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
        
        if (flag == MAP_FAILED)
        {
            memory_auto_mmap_unlock(this);
            pr_err("mmap failed\n");
            return -1;
        }
    }

    // 更新水位线到新地址
    void* final_start = (void*)((unsigned long)memory_auto_mmap_get_start(this) + mmap_times * extern_size);
    memory_auto_mmap_set_start(this, final_start);

    memory_auto_mmap_unlock(this);

    return 0;    
}


/**
 * @brief 释放内存映射器管理的所有已映射内存
 * * 计算从基地址 (start_address) 到当前水位线 (start) 之间的所有内存，
 * 调用 munmap 归还给系统。
 * * @param this 指向 memory_auto_mmap 结构体的指针
 * * @return int 成功返回 0
 */
int memory_auto_mmap_release(struct memory_auto_mmap* this)
{
    void* start_mmap_address = memory_auto_mmap_get_start_address(this);
    size_t mapped_size = (unsigned long)memory_auto_mmap_get_start(this) - (unsigned long)start_mmap_address;
    
    if (mapped_size > 0) {
        munmap(start_mmap_address, mapped_size);
    }
    
    return 0;
}











#endif 