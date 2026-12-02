#ifndef _SINGLE_MEMORY_AREA_H_
#define _SINGLE_MEMORY_AREA_H_

#include <stdint.h>
#include "bitops.h"


// 内存类型标志 (位 0-7)
#define MEM_TYPE_MASK        0xFF
#define MEM_TYPE_DRAM        (0x01 << 0)    // 通用DRAM
#define MEM_TYPE_SRAM        (0x01 << 1)    // 静态RAM
#define MEM_TYPE_TCM         (0x01 << 2)    // 紧耦合内存
#define MEM_TYPE_ROM         (0x01 << 3)    // 只读内存
#define MEM_TYPE_FLASH       (0x01 << 4)    // Flash内存
#define MEM_TYPE_NVRAM       (0x01 << 5)    // 非易失性RAM
#define MEM_TYPE_GPU         (0x01 << 6)    // GPU专用内存
#define MEM_TYPE_ACP         (0x01 << 7)    // 协处理器内存

// 内存技术标志 (位 8-15)
#define MEM_TECH_MASK        (0xFF << 8)
#define MEM_TECH_DDR         (0x01 << 8)     // DDR技术
#define MEM_TECH_DDR2        (0x01 << 9)     // DDR2
#define MEM_TECH_DDR3        (0x01 << 10)    // DDR3  
#define MEM_TECH_DDR4        (0x01 << 11)    // DDR4
#define MEM_TECH_LPDDR       (0x01 << 12)    // LPDDR
#define MEM_TECH_LPDDR2      (0x01 << 13)    // LPDDR2
#define MEM_TECH_LPDDR3      (0x01 << 14)    // LPDDR3
#define MEM_TECH_LPDDR4      (0x01 << 15)    // LPDDR4

// 内存属性标志 (位 16-23)
#define MEM_ATTR_DMA         (0x01 << 16)   // 可DMA访问
#define MEM_ATTR_NOCACHE     (0x01 << 17)   // 不可缓存
#define MEM_ATTR_WRITECOMB   (0x01 << 18)   // 写合并
#define MEM_ATTR_SECURE      (0x01 << 19)   // 安全内存
#define MEM_ATTR_NONSECURE   (0x01 << 20)   // 非安全内存
#define MEM_ATTR_EXECUTABLE  (0x01 << 21)   // 可执行
#define MEM_ATTR_RESERVED    (0x01 << 22)   // 保留内存
#define MEM_ATTR_NOMAP       (0x01 << 23)   // 不映射到内核

// 内存性能标志 (位 24-31) - 可用于speed的补充
#define MEM_PERF_HIGH        (0x01 << 24)   // 高性能内存
#define MEM_PERF_LOW         (0x01 << 25)   // 低性能内存
#define MEM_PERF_LATENCY     (0x01 << 26)   // 低延迟内存
#define MEM_PERF_BANDWIDTH   (0x01 << 27)   // 高带宽内存

#define MEM_HIGHMEM          (0x01 << 28)   // 高端内存



struct single_memory_area 
{
    unsigned int flag;
    unsigned int speed;
    size_t start;
    size_t size;
};


/**
 * @brief 获取对象内存占用大小
 *  
 * @return size_t 
 */
static inline size_t single_memory_area_size(){   
    return sizeof(struct single_memory_area);
}


/**
 * @brief 初始化对象作为构造函数
 * 
 * @param this 
 * @return int 
 */
static inline int single_memory_area_init(struct single_memory_area* this){   
    this->flag  = 0;
    this->start = 0;
    this->size  = 0;
    this->speed = 0;
    return 0;
}



static inline int single_memory_area_set_flag(struct single_memory_area* this,unsigned int flag){
    this->flag = flag;
    return 0;
}
static inline int single_memory_area_set_start(struct single_memory_area* this,void* start){
    this->start = (size_t)start; 
    return 0;
}
static inline int single_memory_area_set_size(struct single_memory_area* this,size_t size){
    this->size  = size;
    return 0;
}
static inline int single_memory_area_set_speed(struct single_memory_area* this,unsigned int speed){
    this->speed = speed;
    return 0;
}


static inline void* single_memory_area_get_start(struct single_memory_area* this){
    return (void*)this->start; 
}
static inline size_t single_memory_area_get_size(struct single_memory_area* this){
    return this->size;
}
static inline unsigned int single_memory_area_get_flag(struct single_memory_area* this){
    return this->flag;
}
static inline unsigned int single_memory_area_get_speed(struct single_memory_area* this){
    return this->speed;
}



/**
 * @brief 执行数据拷贝
 * 
 * @param this 
 * @param from 
 * @return int 
 */
static inline int single_memory_area_copy(struct single_memory_area* this,struct single_memory_area* from)
{
    this->flag  = from->flag;
    this->start = from->start; 
    this->size  = from->size;
    this->speed = from->speed;
    return 0;
}



/**
 * @brief 判断两个地址是否相交，未相交返回0 ，相交返回1
 * 
    this:   ||||||||||||||||
    comper:        |||||||||||||||||||||    

    this:          ||||||||||||||||
    comper: ||||||||||||||||    
 * 
 * @param this 
 * @param comper 
 * @return int 
 */

static inline int single_memory_area_check_in_area(struct single_memory_area* this,struct single_memory_area* comper)
{
    if(comper->size == 0) return 0;

    if(this->start <= comper->start && this->start + this->size >= comper->start )     //如果对比内存区域的起始地址大于当前内存区域起始地址，且当前地址的结束地址大于对比区域的起始地址则说明重合
        return 1;

    else if(comper->start < this->start && comper->start + comper->size > this->start) //如果对比内存区域的起始地址小于当前内存区域起始地址，且对比区域的结束地址大于当前内存的起始地址则说明重合
        return 1;

    return 0;
}



/**
 * @brief 确认地址是否属于当前区域，未相交返回0 ，相交返回1
 * 
 * @param this 
 * @param comper 
 * @return int 
 */
static inline int single_memory_area_simple_check_in_area(struct single_memory_area* this,void* address){
    if(this->start <= (size_t)address && (size_t)address <= this->start + this->size  ){
        return 1;
    }
    return 0;
}



//辅助大小判断函数
static inline int __single_memory_area_safe_lte_end(size_t start1, size_t size1, size_t start2, size_t size2) {
    int ovf2 = (size2 > 0 && start2 + size2 < start2);// 检查区域2是否溢出回绕。如果溢出，它的逻辑结束地址是无穷大。
    if (ovf2) return 1; // 区域2结束于无穷大，区域1一定小于等于它。
    int ovf1 = (size1 > 0 && start1 + size1 < start1);// 检查区域1是否溢出回绕。
    if (ovf1) return 0; // 区域1结束于无穷大，而区域2没有，所以返回假。

    size_t end2 = start2 + size2;
    if (size1 == 0) return start1 <= end2; // 空区域只需判断起始点
    if (start1 >= end2) return 0; // 区域1的起点已经在区域2的终点之后（或重合），肯定不满足小于等于。
    return (size1 <= end2 - start1);
} 
/**
 * @brief 
    对区域进行布尔运算,对当前区域进行分割
    如果被分割出两个区域，则当前区域为低地址区域，new 填充为高地址区域，返回 1
    如果无相交则                  ，new 不变 ,返回- 1 
    如果被分割出为单个区域         ，new 不变 ,返回 0 
    如果整个区域都被覆盖则全部置0  ，new 不变 ,返回 2
    A {
       this:   ||||||||||||||||
       new:            
    }
    B{
        this:   |||||||||||
        new:    ||||||||||||||||

        this:   ||||||||||||||||
        new:    ||||||||||||||||    
    }{
        this:   ||||||||||||||||
        new:    ||||||||       
    }
    C{
        this:   |||||||||||
        new:      ||||||||||||      
    }{
        this:   |||||||||||
        new:      |||||||            
    }
    D{
        this:     ||||||||
        new:    ||||||||||||     

        this:     ||||||||
        new:    |||||||
    }
*/
static inline int single_memory_area_sub(struct single_memory_area* this,struct single_memory_area* new){
    if(new->size == 0) return -1; //无相交，直接返回-1

    if(this->start == new->start)   //最多的情况为起始地址相同
    {
        if(this->size <= new->size) //如果传入地址完全覆盖当前地址，则直接置为 0 返回 2，这是常用操作一般用于整段地址无效化
        {
            this->size  = 0;
            this->start = 0;
            return 2;
        }
        else                       //减去的大小小于当前大小时，则说明是对内存前段无效化,第二常用的配置禁止区域的模式 
        {
            this->start = this->start + new->size; 
            this->size  = this->size  - new->size; 
            return 0;
        }
    }

    if(single_memory_area_check_in_area(this,new) == 0){       //直接判断是否存在相交，如果没有相交则返回0
        return -1;
    }

    if(this->start < new->start){                                   //如果当前内存区域的起始地址小于设定地址,这是第二种最可能发生的情况
        
        if (__single_memory_area_safe_lte_end(this->start, this->size, new->start, new->size))     //如果当前内存区域的结束地址等于或小于设定地址的结束地址，说明后半部分需要无效化处理                                         
        {
            this->size = new->start - this->start;
            return 0;
        }
        else //if(this->start + this->size > new->start + new->size)     //如果当前内存区域的结束地址大于设定地址的结束地址，说明分割成两块内存
        {
            size_t this_end = this->start + this->size;           //记录当前结点的结束地址
            
            this->size = new->start - this->start;                //更新当前地址的空间大小

            new->flag = this->flag;                               //继承标识符
            new->start = new->start + new->size;                  //更新新内存块起始地址移动到尾部
            new->size  = this_end   - new->start;                 //更新新内存块大小
            new->speed = this->speed;                             //更新内存速度
            return 1;            
        } 
    }
    if(this->start > new->start)                                 //当前区域起始地址大于设定地址,则说明是对内存前半部分无效化
    {
        if(__single_memory_area_safe_lte_end(this->start, this->size, new->start, new->size)){
            this->size  = 0;
            this->start = 0;
            return 2;
        }
        else
        {
            size_t this_end = this->start + this->size;
            this->start = new->size + new->start;      
            this->size  = this_end - this->start;    
            return 0;        
        }
    }
    return 0;
}



/**
 * @brief   初始化执行分割函数,用于初始化伙伴系统
            第一个传入参数为待分割的内存区域。第二个参数为实际被分割出的符合大小的区域，
            执行后第一个参数被自动更新，第二个参数填充实际可用的区域
 * 
 * @param this 
 * @param new 
 * @return size_t 
 */
static size_t single_memory_area_buddy_system_init_split_buddy(struct single_memory_area* this,struct single_memory_area* new) 
{
    size_t split_size = 0x01 << find_first_zero(~((size_t)single_memory_area_get_start(this)|keep_only_leftmost_one_size_t(single_memory_area_get_size(this))));
    new->start  = this->start;
    new->size   = split_size;
    this->size  = this->size - split_size;
    this->start = this->start + split_size;
    return split_size;
}



/**
 * @brief 数据清理函数，简单将所有数字置为0
 * 
 * @param this 
 * @return int 
 */
static inline int single_memory_area_clean(struct single_memory_area* this){
    this->flag = 0;
    this->size = 0;
    this->start = 0;
    this->speed = 0;
    return 0;
}



/**
 * @brief 判断是否符合传入的flag，符合返回1，不符合返回0
 * 
 * @param this 
 * @param flag 
 * @return int 
 */
static inline int single_memory_area_check_flag(struct single_memory_area* this,unsigned int flag)
{
    if((this->flag & flag) == flag){
        return 1;
    }
    return 0;
}



/**
 * @brief 析构函数
 * 
 * @param this 
 * @return int 
 */
static inline int single_memory_area_release(struct single_memory_area* this){   
    single_memory_area_clean(this);
    return 0;
}


#endif 