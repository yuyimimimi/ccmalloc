// 自动生成的Switch函数
// 源数据: mmap_page_array.json
// 数组长度: 20
// 函数前缀: mmap_page_array
// 生成时间: 2025-11-03 20:50:49
// 注意: 支持C表达式计算，所有数字用括号包裹

#ifndef MMAP_PAGE_ARRAY_SWITCH_H
#define MMAP_PAGE_ARRAY_SWITCH_H 

#include <stddef.h>



/**
 * @brief 通过下标获取数组值
 * @param index 下标 (0-19)
 * @return 对应的值，下标越界返回默认值
 */
static inline size_t mmap_page_array_get_value_by_index(int index) {
    switch(index) {
        case (0): return (1024*4);
        case (1): return (1024*8);
        case (2): return (1024*12);
        case (3): return (1024*16);
        case (4): return (1024*20);
        case (5): return (1024*24);
        case (6): return (1024*28);
        case (7): return (1024*32);
        case (8): return (1024*40);
        case (9): return (1024*(48+4));
        case (10): return (1024*(56+4));
        case (11): return (1024*(64+4));
        case (12): return (1024*(80+4));
        case (13): return (1024*(96+4));
        case (14): return (1024*(128+4));
        case (15): return (1024*(160+4));
        case (16): return (1024*(196+4));
        case (17): return (1024*(256+4));
        case (18): return (1024*(384+4));
        case (19): return (1024*(512+4));
        default: 
            return 1024*4;
    }
}

/**
 * @brief 通过值获取下标
 * @param value 要查找的值
 * @return 对应的下标，找不到返回-1
 */
static inline int mmap_page_array_get_index_by_value(size_t value) {
    switch(value) {
        case (1024*4): return (0);
        case (1024*8): return (1);
        case (1024*12): return (2);
        case (1024*16): return (3);
        case (1024*20): return (4);
        case (1024*24): return (5);
        case (1024*28): return (6);
        case (1024*32): return (7);
        case (1024*40): return (8);
        case (1024*(48+4)): return (9);
        case (1024*(56+4)): return (10);
        case (1024*(64+4)): return (11);
        case (1024*(80+4)): return (12);
        case (1024*(96+4)): return (13);
        case (1024*(128+4)): return (14);
        case (1024*(160+4)): return (15);
        case (1024*(196+4)): return (16);
        case (1024*(256+4)): return (17);
        case (1024*(384+4)): return (18);
        case (1024*(512+4)): return (19);
        default: 
            return (-1);
    }
}

/**
 * @brief 获取数组长度
 * @return 数组长度
 */
static inline size_t mmap_page_array_get_array_length() {
    return (20);
}

/**
 * @brief 向上对齐查找 - 找到第一个大于等于目标值的下标
 * @param target 目标值
 * @return 对应的下标，如果所有值都小于目标值返回-1
 */
static inline int mmap_page_array_find_ceil_index(size_t target) {
    switch(target) {
        case (0) ... (1024*4): return (0);
        case (1024*4 + 1) ... (1024*8): return (1);
        case (1024*8 + 1) ... (1024*12): return (2);
        case (1024*12 + 1) ... (1024*16): return (3);
        case (1024*16 + 1) ... (1024*20): return (4);
        case (1024*20 + 1) ... (1024*24): return (5);
        case (1024*24 + 1) ... (1024*28): return (6);
        case (1024*28 + 1) ... (1024*32): return (7);
        case (1024*32 + 1) ... (1024*40): return (8);
        case (1024*40 + 1) ... (1024*(48+4)): return (9);
        case (1024*(48+4) + 1) ... (1024*(56+4)): return (10);
        case (1024*(56+4) + 1) ... (1024*(64+4)): return (11);
        case (1024*(64+4) + 1) ... (1024*(80+4)): return (12);
        case (1024*(80+4) + 1) ... (1024*(96+4)): return (13);
        case (1024*(96+4) + 1) ... (1024*(128+4)): return (14);
        case (1024*(128+4) + 1) ... (1024*(160+4)): return (15);
        case (1024*(160+4) + 1) ... (1024*(196+4)): return (16);
        case (1024*(196+4) + 1) ... (1024*(256+4)): return (17);
        case (1024*(256+4) + 1) ... (1024*(384+4)): return (18);
        case (1024*(384+4) + 1) ... (1024*(512+4)): return (19);
        default: return (-1);  // 超过最大值
    }
}

/**
 * @brief 获取向上对齐的值
 * @param target 目标值
 * @return 第一个大于等于目标值的数组元素，找不到返回0
 */
static inline size_t mmap_page_array_get_ceil_value(size_t target) {
    int index = mmap_page_array_find_ceil_index(target);
    if (index >= 0) {
        return mmap_page_array_get_value_by_index(index);
    }
    return (0);
}

#endif // MMAP_PAGE_ARRAY_SWITCH_H
