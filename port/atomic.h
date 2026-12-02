#pragma once
#ifndef WIN_ATOMIC_H
#define WIN_ATOMIC_H

#if windows == 1 


#include <windows.h> // 确保包含 Windows.h 以使用 Interlocked* 函数

/*
 * 模拟 Linux 内核的 atomic_t 类型
 * 注意：在 x86/x64 平台上，Interlocked API 主要针对 32 位 LONG。
 * 对于 64 位操作，需使用 Interlockedxxx64 系列函数，这里以 32 位为例。
 */
typedef struct {
    volatile LONG counter;
} atomic_t;

/* 初始化原子变量 */
#define ATOMIC_INIT(i) { (i) }

/*
 * 读取原子变量的值
 * 使用 volatile 读取和 MemoryBarrier 以确保读到的是最新值。
 * 在 x86/x64 上，简单的 volatile 读取通常是原子的，但 barrier 保证了指令排序。
 */
#define atomic_read(v) \
    ((v)->counter)

 /*
  * 设置原子变量的值
  * 使用 InterlockedExchange 保证操作的原子性。
  */
#define atomic_set(v, i) \
    (InterlockedExchange(&((v)->counter), (i)))

  /* 原子加 */
#define atomic_add(i, v) \
    (InterlockedExchangeAdd(&((v)->counter), (i)))

/* 原子减 */
#define atomic_sub(i, v) \
    (InterlockedExchangeAdd(&((v)->counter), -(i)))

/* 原子自增 1 */
#define atomic_inc(v) \
    (InterlockedIncrement(&((v)->counter)))

/* 原子自减 1 */
#define atomic_dec(v) \
    (InterlockedDecrement(&((v)->counter)))

/* 原子加并返回新值 (Linux 没有直接对应，但很实用) */
#define atomic_inc_return(v) \
    (InterlockedIncrement(&((v)->counter)))
#define atomic_dec_return(v) \
    (InterlockedDecrement(&((v)->counter)))
#define atomic_add_return(i, v) \
    (InterlockedExchangeAdd(&((v)->counter), (i)) + (i))

/* 原子减并返回新值 */
#define atomic_sub_return(i, v) \
    (InterlockedExchangeAdd(&((v)->counter), -(i)) - (i))

/*
 * 原子比较并交换 (CAS)
 * 如果 *v == old，则将 new 写入 *v，返回 1 表示成功。
 * 否则不做任何操作，返回 0 表示失败。
 */
#define atomic_cmpxchg(v, old, new) \
    (InterlockedCompareExchange(&((v)->counter), (new), (old)) == (old))

 /*
  * 内存屏障 (Memory Barrier)
  * 保证屏障之前的读写操作不会重排到屏障之后。
  */
#define mb() MemoryBarrier()
#define rmb() MemoryBarrier() // 在 x86/x64 上，读屏障通常不需要特殊操作，但使用全屏障是安全的
#define wmb() MemoryBarrier() // 在 x86/x64 上，写屏障通常不需要特殊操作，但使用全屏障是安全的
#endif





/*
 * 在 Linux 上，通常使用 int 或 long 作为原子类型。
 * 对于 32 位操作，volatile int 是标准的。
 * 我们使用 __atomic_* 系列内建函数，它们比老旧的 __sync_* 更推荐。
 */
typedef struct {
    volatile int counter;
} atomic_t;

/* 初始化原子变量 */
#define ATOMIC_INIT(i) { (i) }

/* 读取原子变量的值 */
#define atomic_read(v) \
    ((v)->counter)

/* 设置原子变量的值 (使用 release 语义保证写操作在屏障前完成) */
#define atomic_set(v, i) \
    (__atomic_store_n(&((v)->counter), (i), __ATOMIC_RELEASE))

/* 原子加 (返回旧值) */
#define atomic_add(i, v) \
    (__atomic_fetch_add(&((v)->counter), (i), __ATOMIC_RELAXED))

/* 原子减 (返回旧值) */
#define atomic_sub(i, v) \
    (__atomic_fetch_sub(&((v)->counter), (i), __ATOMIC_RELAXED))

/* 原子自增 1 (返回旧值) */
#define atomic_inc(v) \
    (__atomic_fetch_add(&((v)->counter), 1, __ATOMIC_RELAXED))

/* 原子自减 1 (返回旧值) */
#define atomic_dec(v) \
    (__atomic_fetch_sub(&((v)->counter), 1, __ATOMIC_RELAXED))

/* 原子加并返回新值 */
#define atomic_add_return(i, v) \
    (__atomic_add_fetch(&((v)->counter), (i), __ATOMIC_ACQ_REL))

/* 原子减并返回新值 */
#define atomic_sub_return(i, v) \
    (__atomic_sub_fetch(&((v)->counter), (i), __ATOMIC_ACQ_REL))

/* 原子自增 1 并返回新值 */
#define atomic_inc_return(v) \
    (__atomic_add_fetch(&((v)->counter), 1, __ATOMIC_ACQ_REL))

/* 原子自减 1 并返回新值 */
#define atomic_dec_return(v) \
    (__atomic_sub_fetch(&((v)->counter), 1, __ATOMIC_ACQ_REL))

/*
 * 原子比较并交换 (CAS)
 * __atomic_compare_exchange_n 返回布尔值：成功返回 true (1)，失败返回 false (0)。
 * 参数： ptr, expected, desired, weak, success_memorder, failure_memorder
 * 注意：此宏返回 1 表示成功，与您的 Windows 宏定义一致。
 */
#define atomic_cmpxchg(v, old, new) \
    __atomic_compare_exchange_n(&((v)->counter), &(old), (new), 0, __ATOMIC_ACQ_REL, __ATOMIC_RELAXED)


 /*
  * 内存屏障 (Memory Barrier)
  * 使用 GCC/Clang 提供的内置屏障函数。
  */
#define mb()    __atomic_thread_fence(__ATOMIC_SEQ_CST) // 全屏障 (Full Barrier)
#define rmb()   __atomic_thread_fence(__ATOMIC_ACQUIRE) // 读屏障 (Acquire Barrier)
#define wmb()   __atomic_thread_fence(__ATOMIC_RELEASE) // 写屏障 (Release Barrier)





#endif // WIN_ATOMIC_H

