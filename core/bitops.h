
#ifndef MM_BIT_OPS
#define MM_BIT_OPS

#include <stdint.h>
#include <stddef.h>

#define arch_bit_length 64



static inline int __find_first_zero_bit(uint32_t data) {                                 //@Reliable
	int offset = 0;
	
	if((data & 0x0f) == 0xf){
		data = data >> 4;
		offset +=4;
	}

	if((data &0x03) == 0x03){
		data = data >> 2;
		offset += 2;
	}

	if((data & 0x01)==0x01){
		offset += 1;
	}

	return offset;
}

#if arch_bit_length == 64
static inline uint16_t __extract_byte_with_offset(uint64_t data)                         //@Reliable
#elif   arch_bit_length == 32
static inline uint32_t __extract_byte_with_offset(uint32_t data)                         //@Reliable
#endif
{
	uint8_t offset_count = 0;
#if defined(arch_bit_length) && arch_bit_length == 64
	
	if ((data & 0x00000000ffffffff) == 0x00000000ffffffff){
		if ((data & 0xffffffff00000000) == 0xffffffff00000000){
			return 0xff;
		}
		data = data >> 32;		
		offset_count +=4;
	}
#endif
	if ((data & 0xffff) == 0xffff)
	{
		#if arch_bit_length != 64
		if ((data & 0xffff0000) == 0xffff0000){
			return 0xff;		
		}
		#endif
		data = data >> 16;
		offset_count += 2;
	}
	if((data & 0xff) == 0xff){
	    offset_count += 1;
		data = data >> 8;
	}
	return (uint16_t)((data & 0xff) | (offset_count << 8));;
}



static inline int find_first_zero(size_t data)                       //@Reliable
{
	uint32_t byte = __extract_byte_with_offset(data);
    if ((byte & 0xff) == 0xff){
        return -1;
	}
    int i = __find_first_zero_bit(byte & 0xff) + ((byte & 0xff00) >> 8) * 8; 
    return i;
}


#if arch_bit_length == 64
static inline size_t keep_only_leftmost_one_size_t(size_t n) {
    if (n == 0) {
        return 0;
    }
    
    n |= n >> 1;
    n |= n >> 2; 
    n |= n >> 4;
    n |= n >> 8;
    n |= n >> 16;
    n |= n >> 32; 

    return (n + 1) >> 1; 
}
#elif   arch_bit_length == 32
static inline size_t keep_only_leftmost_one_size_t(size_t n) {         //@Reliable
    if (n == 0) {
        return 0;
    }
    
    n |= n >> 1;
    n |= n >> 2;
    n |= n >> 4;
    n |= n >> 8;
    n |= n >> 16;
    // 移除了64位特有的 n >> 32 操作
    
    return (n + 1) >> 1;
}
#endif


static inline size_t keep_only_rightmost_one_size_t(size_t n)          //@Reliable
{
	if(n == 0) return 0;
	size_t offset = (0x01 << find_first_zero(~n));
	return offset;
}




/*
    从右往左查询最后一个1所在的偏移量
*/
static inline int find_last_set_bit(size_t data) {                         //@Reliable
    if (data == 0) {
        return 0; 
    }
    data = keep_only_leftmost_one_size_t(data);
    return find_first_zero(~data);
}



#endif

