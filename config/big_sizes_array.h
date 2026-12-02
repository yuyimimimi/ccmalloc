// 自动生成的Switch函数
// 源数据: big_sizes_array.json
// 数组长度: 66
// 函数前缀: big_sizes_array
// 生成时间: 2025-11-03 15:13:40
// 注意: 支持C表达式计算，所有数字用括号包裹

#ifndef BIG_SIZES_ARRAY_SWITCH_H
#define BIG_SIZES_ARRAY_SWITCH_H

#include <stddef.h>

static size_t big_sizes_array_array[66] = {
    (144), (160), (176), (192), (208), (224), (240), (256), //16步进
    (288), (320), (352), (384), (416), (448), (480), (512), //32步进
    (576), (640), (704), (768), (832), (896), (960), (1024),//64步进
    (1152), (1280), (1408), (1536), (1664), (1792), (1920), (2048), //128
    (2304), (2560), (2816), (3072), (3328), (3584), (3840), (4096), //256步进
    (512*9), (512*10), (512*11), (512*12), (512*13), (512*14), (512*15), (512*16),//512步进
    (1024*9), (1024*10), (1024*11), (1024*12), (1024*13), (1024*14), (1024*15), (1024*16), //1024步进
    (1024*18), (1024*20), (1024*22), (1024*24),              //2048步进
    (1024*36), (1024*40), (1024*44), (1024*48),              //4096步进
    (1024*56), (1024*64)  
};

#if 0 // __builtin_clzll 优化版（二选一，已禁用，默认使用下方 switch 版）


static inline int big_sizes_array_find_ceil_index(size_t target) 
{
    if (target <= 144) {
        return 0; 
    }

    if (target <= 1024 * 24) 
    {
        target = target - 1;
        int i = 63 - __builtin_clzll((unsigned long long)target) - 4;  //先求log2值并减4 ,得到理想的矩阵的i
        int j = target/(0x01 << (i+1)) - 8;                            //求得理想矩阵的j
        i = i - 3;                                                      //因为少了3行实际需要减去偏移量
        int index = i * 8 + j;                                                   
        return index;
    } 
    else 
    {
    switch(target) {
        case (1024*24 + 1) ... (1024*48):
                            {
                                int index = target / 4096 + 51;
                                if(index < 60) index = 60;
                                return index;
                            }
        case (1024*48 + 1) ... (1024*64):
                            {
                                if(target < 1024*56)
                                    return 64;
                                else 
                                    return (65);
                            } 
        default: return (-1);  // 超过最大值
    }        
    }
    return -1;
}



#endif

static inline size_t big_sizes_array_get_value_by_index(int index) {
    return big_sizes_array_array[index];
}

static inline size_t big_sizes_array_get_array_length() {
    return (66);
}

static inline int big_sizes_array_find_ceil_index(size_t target)
{
    switch(target) {
        case (0) ... (256):
                            {
                                int index = target / 16 - 9;
                                if(index < 0) index = 0;
                                return  index;
                            } 
          
        case (256 + 1) ... (512):
                            {
                                int index = target / 32 - 1;
                                if(index < 8) index = 8;
                                return index;
                            }
        case (512 + 1)  ... (1024): 
                            {
                                int index = target / 64 + 7;
                                if(index < 16) index = 16;
                                return index;                               
                            }
        case (1024 + 1) ... (2048):
                            {
                                int index = target / 128 + 15;
                                if(index < 24) index = 24;
                                return index;           
                            }
        case (2048 + 1) ... (4096): 
                            {
                                int index = target / 256 + 23;
                                if(index < 32) index = 32;
                                return index;                                
                            }
        case (4096 + 1) ... (512*16): 
                            {
                                int index = target / 512 + 31;
                                if(index < 40) index = 40;
                                return index;       
                            }
        case (512*16 + 1)...(1024*16):
                            {
                                int index = target / 1024 + 39;
                                if(index < 48) index = 48;
                                return index;                            
                            }
        case (1024*16 + 1) ... (1024*24):
                            {
                                int index = target / 2048 + 47;
                                if(index < 56) index = 56;
                                return index;
                            }
        case (1024*24 + 1) ... (1024*48):
                            {
                                int index = target / 4096 + 51;
                                if(index < 60) index = 60;
                                return index;
                            }
        case (1024*48 + 1) ... (1024*64):
                            {
                                if(target < 1024*56)
                                    return 64;
                                else 
                                    return (65);
                            } 
        default: return (-1);  // 超过最大值
    }
}




static inline size_t big_sizes_array_get_ceil_value(size_t target) {
    int index = big_sizes_array_find_ceil_index(target);
    if (index >= 0) {
        return big_sizes_array_get_value_by_index(index);
    }
    return (0);
}




#endif // BIG_SIZES_ARRAY_SWITCH_H
