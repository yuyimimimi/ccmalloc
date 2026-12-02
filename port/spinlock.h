#pragma once
#ifndef _WINDOWS_SAFE_SPINLOCK_H
#define _WINDOWS_SAFE_SPINLOCK_H

#if windows == 1 


#ifdef _WIN32
#include <windows.h>

// ǿ�ƶ��� 64 �ֽڣ�����α����
#define SPINLOCK_ALIGN 64

typedef struct {
    volatile LONG lock;
} spinlock_t;

#define SPIN_LOCK_UNLOCKED {0}
#define DEFINE_SPINLOCK(name) __declspec(align(SPINLOCK_ALIGN)) spinlock_t name = SPIN_LOCK_UNLOCKED

// ------------------------ ��ʼ�� ------------------------
static inline void spin_lock_init(spinlock_t* lock) {
    assert(lock != NULL);
    lock->lock = 0;
}

// ------------------------ �������������� ------------------------
static inline void spin_lock(spinlock_t* lock) {
    assert(lock != NULL);
    while (InterlockedCompareExchange(&lock->lock, 1, 0) != 0) {
        _mm_pause();
    }
}


static inline void spin_unlock(spinlock_t* lock) {
    assert(lock != NULL);
    InterlockedExchange(&lock->lock, 0);
}

static inline int spin_trylock(spinlock_t* lock) {
    assert(lock != NULL);
    return (InterlockedCompareExchange(&lock->lock, 1, 0) == 0);
}

// ------------------------ ���ж�״̬�ӿڣ����� Linux API�� ------------------------
static inline void spin_lock_irqsave(spinlock_t* lock, unsigned long* flags) {
    *flags = 0; // Windows �û�ģʽ�޷������ж�
    spin_lock(lock);
}

static inline void spin_unlock_irqrestore(spinlock_t* lock, unsigned long flags) {
    (void)flags;
    spin_unlock(lock);
}

static inline void spin_lock_irq(spinlock_t* lock) { spin_lock(lock); }
static inline void spin_unlock_irq(spinlock_t* lock) { spin_unlock(lock); }
static inline void spin_lock_bh(spinlock_t* lock) { spin_lock(lock); }
static inline void spin_unlock_bh(spinlock_t* lock) { spin_unlock(lock); }

// ------------------------ SAFE ��װ��Debug ģʽ�ã� ------------------------
static inline void safe_spin_lock(spinlock_t* lock) {
    assert(lock != NULL);
    uint32_t val = lock->lock;
    if (val != 0 && val != 1) {
        fprintf(stderr, "[FATAL] Corrupted spinlock %p detected (value=0x%x)\n", (void*)lock, val);
        abort();
    }
    spin_lock(lock);
}

static inline void safe_spin_unlock(spinlock_t* lock) {
    assert(lock != NULL);
    uint32_t val = lock->lock;
    if (val != 0 && val != 1) {
        fprintf(stderr, "[FATAL] Corrupted spinlock %p detected during unlock (value=0x%x)\n", (void*)lock, val);
        abort();
    }
    spin_unlock(lock);
}

// ------------------------ ��д�� ------------------------
typedef struct {
    spinlock_t lock;
    volatile LONG readers;
} rwlock_t;

#define RW_LOCK_UNLOCKED {SPIN_LOCK_UNLOCKED, 0}
#define DEFINE_RWLOCK(name) __declspec(align(SPINLOCK_ALIGN)) rwlock_t name = RW_LOCK_UNLOCKED

static inline void rwlock_init(rwlock_t* rw) {
    assert(rw != NULL);
    spin_lock_init(&rw->lock);
    rw->readers = 0;
}

static inline void read_lock(rwlock_t* rw) {
    spin_lock(&rw->lock);
    InterlockedIncrement(&rw->readers);
    spin_unlock(&rw->lock);
}

static inline void read_unlock(rwlock_t* rw) {
    InterlockedDecrement(&rw->readers);
}

static inline void write_lock(rwlock_t* rw) {
    spin_lock(&rw->lock);
    while (InterlockedCompareExchange(&rw->readers, 0, 0) != 0) {
        _mm_pause();
    }
}

static inline void write_unlock(rwlock_t* rw) {
    spin_unlock(&rw->lock);
}

static inline int write_trylock(rwlock_t* rw) {
    if (spin_trylock(&rw->lock)) {
        if (InterlockedCompareExchange(&rw->readers, 0, 0) == 0) return 1;
        spin_unlock(&rw->lock);
    }
    return 0;
}

// ------------------------ ԭ�������� CPU relax ------------------------

#define barrier() _ReadWriteBarrier()
#define cpu_relax() _mm_pause()

#endif



#elif linux == 1

// -------------------------------------------------------------------------
// LINUX / GCC / CLANG 兼容层
// -------------------------------------------------------------------------

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <sys/types.h>

// GCC/Clang 提供了 CPU relax 内建函数，等同于 _mm_pause()
#define cpu_relax() __builtin_ia32_pause()

// 强制对齐 64 字节，防止伪共享
#define SPINLOCK_ALIGN 64

typedef struct {
    volatile int lock;
} spinlock_t;


#define SPIN_LOCK_UNLOCKED {0}
#define DEFINE_SPINLOCK(name) spinlock_t name  = SPIN_LOCK_UNLOCKED

// ------------------------ 初始化 ------------------------
static inline void spin_lock_init(spinlock_t* lock) {
    assert(lock != NULL);
    // 使用原子写来确保初始化对所有核心可见
    __atomic_store_n(&lock->lock, 0, __ATOMIC_RELEASE);
}

// ------------------------ 自旋锁操作 ------------------------
static inline void spin_lock(spinlock_t* lock) {
    assert(lock != NULL);
    // 使用 Compare-And-Swap (CAS) 自旋
    // 尝试将 0 (unlocked) 换成 1 (locked)
    int expected = 0;
    while (!__atomic_compare_exchange_n(&lock->lock, &expected, 1, 0, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED)) {
        cpu_relax(); // 告知 CPU 处于自旋状态，减少功耗
        expected = 0; // CAS 失败后需要重新加载期望值
    }
}


static inline void spin_unlock(spinlock_t* lock) {
    assert(lock != NULL);
    // 释放锁，使用 Release 语义确保临界区内的写操作先于解锁完成
    __atomic_store_n(&lock->lock, 0, __ATOMIC_RELEASE);
}

static inline int spin_trylock(spinlock_t* lock) {
    assert(lock != NULL);
    int expected = 0;
    // 尝试将 0 换成 1。成功返回 true (1)，失败返回 false (0)。
    return __atomic_compare_exchange_n(&lock->lock, &expected, 1, 0, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED);
}

// ------------------------ 中断状态接口 (用户态空操作) ------------------------
// 在用户态无法操作中断，这些宏仅用于兼容性
static inline void spin_lock_irqsave(spinlock_t* lock, unsigned long* flags) {
    *flags = 0;
    spin_lock(lock);
}

static inline void spin_unlock_irqrestore(spinlock_t* lock, unsigned long flags) {
    (void)flags;
    spin_unlock(lock);
}

static inline void spin_lock_irq(spinlock_t* lock) { spin_lock(lock); }
static inline void spin_unlock_irq(spinlock_t* lock) { spin_unlock(lock); }
static inline void spin_lock_bh(spinlock_t* lock) { spin_lock(lock); }
static inline void spin_unlock_bh(spinlock_t* lock) { spin_unlock(lock); }


// ------------------------ SAFE 封装 (Debug 模式用) ------------------------
static inline void safe_spin_lock(spinlock_t* lock) {
    assert(lock != NULL);
    // 在 Linux 上，我们直接使用原子读取
    int val = __atomic_load_n(&lock->lock, __ATOMIC_RELAXED);
    if (val != 0 && val != 1) {
        fprintf(stderr, "[FATAL] Corrupted spinlock %p detected (value=0x%x)\n", (void*)lock, val);
        abort();
    }
    spin_lock(lock);
}

static inline void safe_spin_unlock(spinlock_t* lock) {
    assert(lock != NULL);
    int val = __atomic_load_n(&lock->lock, __ATOMIC_RELAXED);
    if (val != 1) { // 解锁时，预期值为 1 (locked)
        fprintf(stderr, "[FATAL] Corrupted spinlock %p detected during unlock (value=0x%x)\n", (void*)lock, val);
        abort();
    }
    spin_unlock(lock);
}


// ------------------------ 读写锁 ------------------------
// Linux 版本的读写锁
typedef struct {
    spinlock_t lock;
    volatile int readers; // 使用 int 作为读者计数器
} __attribute__((aligned(SPINLOCK_ALIGN))) rwlock_t;

#define RW_LOCK_UNLOCKED {SPIN_LOCK_UNLOCKED, 0}
#define DEFINE_RWLOCK(name) rwlock_t name __attribute__((aligned(SPINLOCK_ALIGN))) = RW_LOCK_UNLOCKED

static inline void rwlock_init(rwlock_t* rw) {
    assert(rw != NULL);
    spin_lock_init(&rw->lock);
    rw->readers = 0; // 读者计数无需原子操作，因为它被 spinlock 保护
}

// 读锁：简单地通过自旋锁保护计数器递增
static inline void read_lock(rwlock_t* rw) {
    spin_lock(&rw->lock);
    __atomic_add_fetch(&rw->readers, 1, __ATOMIC_RELAXED); // 计数器原子递增
    spin_unlock(&rw->lock);
}

// 读解锁：原子递减计数器
static inline void read_unlock(rwlock_t* rw) {
    __atomic_sub_fetch(&rw->readers, 1, __ATOMIC_RELEASE); // 计数器原子递减，使用 Release 语义
}

// 写锁：获取自旋锁，然后等待读者计数为 0
static inline void write_lock(rwlock_t* rw) {
    spin_lock(&rw->lock);
    // 自旋等待读者计数器归零
    while (__atomic_load_n(&rw->readers, __ATOMIC_ACQUIRE) != 0) {
        cpu_relax();
    }
}

static inline void write_unlock(rwlock_t* rw) {
    spin_unlock(&rw->lock);
}

static inline int write_trylock(rwlock_t* rw) {
    if (spin_trylock(&rw->lock)) {
        // 只有在读者计数为 0 时才成功获取写锁
        if (__atomic_load_n(&rw->readers, __ATOMIC_RELAXED) == 0) return 1;
        spin_unlock(&rw->lock);
    }
    return 0;
}


// ------------------------ 屏障 ------------------------
// Full Barrier (相当于 Windows 的 MemoryBarrier 或 _ReadWriteBarrier)
#define barrier() __atomic_thread_fence(__ATOMIC_SEQ_CST)

#endif

#endif // _WINDOWS_SAFE_SPINLOCK_H



