#ifndef  SMALL_BITMAP_H
#define  SMALL_BITMAP_H

#define arch_bit_length 64
#include "bitops.h"

#define SMALL_BITMAP_SUCCESS       0   // 成功
#define SMALL_BITMAP_FULL         -1   // 位图已满
#define SMALL_BITMAP_NOT_FOUND    -2   // 未找到空闲位

#define SMALL_BITMAP_TRUE          1
#define SMALL_BITMAP_FALSE         0


struct small_bitmap {
	uint8_t length;
#if  arch_bit_length == 64
	uint64_t data;
#elif   arch_bit_length == 32
	uint32_t data;
#endif
};



static inline int __small_bitmap_find_first_zero_bit(uint32_t data) {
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


/*-------------------------------------------------------  -------------------------------------------------------*/


#ifdef __GCC__
#if arch_bit_length == 64
#define FIND_FIRST_ZERO(data) __builtin_ctzll(~(data))
#elif arch_bit_length == 32
#define FIND_FIRST_ZERO(data) __builtin_ctzl(~(data))
#endif
#endif


static inline int small_bitmap_find_free(struct small_bitmap* bitmap)
{
	#ifdef __GCC__
     int index = FIND_FIRST_ZERO(bitmap->data);
    return index;
	#else
	uint32_t byte = __extract_byte_with_offset(bitmap->data);
    if ((byte & 0xff) == 0xff){
        return SMALL_BITMAP_FULL;
	}
    int i = __small_bitmap_find_first_zero_bit(byte & 0xff) + ((byte & 0xff00) >> 8) * 8; 
	if (i >= bitmap->length){
        return SMALL_BITMAP_FULL;		
	}
    else
        return i;
	#endif
}


static inline void small_bitmap_set_1(struct small_bitmap* bitmap, uint8_t offset)
{
	bitmap->data = bitmap->data | (0x01ULL << offset);
}

static inline int small_bitmap_set(struct small_bitmap* bitmap, uint8_t offset, uint8_t flag)
{
	if (offset >= bitmap->length)
		return SMALL_BITMAP_FULL;
	if (flag == 1)
		bitmap->data = bitmap->data | (0x01ULL << offset);
	if (flag == 0)
		bitmap->data = bitmap->data & ~(0x01ULL << offset);

	return SMALL_BITMAP_SUCCESS;
}


static inline int small_bitmap_format(struct small_bitmap* bitmap,uint8_t map_length)
{
	if (map_length > arch_bit_length) {
		return -1;
	}
	bitmap->length = map_length;
	bitmap->data = 0;
	return 0;
}



static inline int small_bitmap_is_full(struct small_bitmap* bitmap) 
{
#if defined(arch_bit_length) && arch_bit_length == 64
	if (bitmap->data == (0xffffffffffffffffULL >> (64 - bitmap->length)))
#elif   arch_bit_length == 32
	if (bitmap->data == (0xffffffffU >> (32 - bitmap->length)))
#endif
		return SMALL_BITMAP_TRUE;
	else
		return SMALL_BITMAP_FALSE;
}


static inline int small_bitmap_is_empty(struct small_bitmap* bitmap)
{
	if (bitmap->data == 0)
		return SMALL_BITMAP_TRUE;
	else
		return SMALL_BITMAP_FALSE;
}

#endif




