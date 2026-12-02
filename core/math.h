#ifndef MATH_H
#define MATH_H

static size_t align_up( size_t value,  size_t alignment) {
    if (alignment == 0) {
        return value;
    }
    return (value + alignment - 1) & ~(alignment - 1);
}

#endif


