// 自动生成的Switch函数
// 源数据: small_sizes_array.json
// 数组长度: 8
// 函数前缀: small_sizes_array
// 生成时间: 2025-11-03 20:50:49
// 注意: 支持C表达式计算，所有数字用括号包裹

#ifndef SMALL_SIZES_ARRAY_SWITCH_H
#define SMALL_SIZES_ARRAY_SWITCH_H

#include <stddef.h>

// 原始数组定义
static size_t small_sizes_array_array[8] = {
    (8), (16), (24), (32), (40), (48), (56), (64)
};

/**
 * @brief 通过下标获取数组值
 * @param index 下标 (0-7)
 * @return 对应的值，下标越界返回默认值
 */
static inline size_t small_sizes_array_get_value_by_index(int index) {
    return small_sizes_array_array[index];
}

/**
 * @brief 通过值获取下标
 * @param value 要查找的值
 * @return 对应的下标，找不到返回-1
 */
static inline int small_sizes_array_get_index_by_value(size_t value) {
    switch(value) {
        case (8): return (0);
        case (16): return (1);
        case (24): return (2);
        case (32): return (3);
        case (40): return (4);
        case (48): return (5);
        case (56): return (6);
        case (64): return (7);
        default: 
            return (-1);
    }
}

/**
 * @brief 获取数组长度
 * @return 数组长度
 */
static inline size_t small_sizes_array_get_array_length() {
    return (8);
}

/**
 * @brief 向上对齐查找 - 找到第一个大于等于目标值的下标
 * @param target 目标值
 * @return 对应的下标，如果所有值都小于目标值返回-1
 */

static inline int small_sizes_array_find_ceil_index(size_t target) 
{
    return (target -1 ) >> 3;
}



/**
 * @brief 获取向上对齐的值
 * @param target 目标值
 * @return 第一个大于等于目标值的数组元素，找不到返回0
 */
static inline size_t small_sizes_array_get_ceil_value(size_t target) {
    int index = small_sizes_array_find_ceil_index(target);
    if (index >= 0) {
        return small_sizes_array_get_value_by_index(index);
    }
    return (0);
}



#endif // SMALL_SIZES_ARRAY_SWITCH_H
