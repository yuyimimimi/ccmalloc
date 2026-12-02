#ifndef MEMORY_POOL_MUTEX_H
#define MEMORY_POOL_MUTEX_H

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

/**
 * @brief 模拟 Linux 内核的 mutex 结构。
 * * 在用户空间，我们使用 POSIX Threads (pthreads) 库的 pthread_mutex_t 
 * 来提供互斥锁功能，它在竞争时会让线程休眠，从而释放 CPU 资源。
 * * 注意：在 Linux 上，pthread_mutex_t 通常基于 Futex 实现，性能优异。
 * 默认使用 PTHREAD_MUTEX_NORMAL 类型，非递归，不进行错误检查。
 */
typedef struct {
    pthread_mutex_t lock;
    // (可选) 可以在此处添加调试或所有者信息，模拟内核的复杂结构
    #if defined(MUTEX_DEBUG)
    int is_locked;
    #endif
} mutex_t;


// --- 模拟内核 API ---

/**
 * @brief 动态初始化一个 mutex 锁。
 * * 对应内核的 mutex_init(mutex_t *lock)
 * @param lock 指向要初始化的 mutex_t 结构体指针。
 */
static inline void mutex_init(mutex_t *lock) {
    // 使用默认属性（PTHREAD_MUTEX_NORMAL），以获得最高性能
    if (pthread_mutex_init(&lock->lock, NULL) != 0) {
        // 实际高性能代码中，通常不会在热路径上处理错误
        fprintf(stderr, "Fatal error: Mutex initialization failed.\n");
        abort(); 
    }
    #if defined(MUTEX_DEBUG)
    lock->is_locked = 0;
    #endif
}

/**
 * @brief 尝试获取 mutex 锁。如果已被持有，线程将休眠。
 * * 对应内核的 mutex_lock(mutex_t *lock)
 * @param lock 指向要锁定的 mutex_t 结构体指针。
 */
static inline void mutex_lock(mutex_t *lock) {
    // pthread_mutex_lock 在竞争时会自动调用 Futex 让线程休眠
    pthread_mutex_lock(&lock->lock);
    #if defined(MUTEX_DEBUG)
    lock->is_locked = 1;
    #endif
}

/**
 * @brief 释放 mutex 锁。如果存在等待线程，将唤醒其中一个。
 * * 对应内核的 mutex_unlock(mutex_t *lock)
 * @param lock 指向要解锁的 mutex_t 结构体指针。
 */
static inline void mutex_unlock(mutex_t *lock) {
    #if defined(MUTEX_DEBUG)
    lock->is_locked = 0;
    #endif
    pthread_mutex_unlock(&lock->lock);
}

/**
 * @brief 尝试获取 mutex 锁，如果失败则立即返回。
 * * 对应内核的 mutex_trylock(mutex_t *lock)
 * @param lock 指向要尝试锁定的 mutex_t 结构体指针。
 * @return 成功返回 0，失败返回非 0 (例如 EBUSY)。
 */
static inline int mutex_trylock(mutex_t *lock) {
    int ret = pthread_mutex_trylock(&lock->lock);
    #if defined(MUTEX_DEBUG)
    if (ret == 0) {
        lock->is_locked = 1;
    }
    #endif
    return ret;
}

/**
 * @brief 销毁 mutex 锁，释放其资源。
 * @param lock 指向要销毁的 mutex_t 结构体指针。
 */
static inline void mutex_destroy(mutex_t *lock) {
    pthread_mutex_destroy(&lock->lock);
}

#endif // MEMORY_POOL_MUTEX_H