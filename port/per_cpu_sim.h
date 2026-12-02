#ifndef PER_CPU_SIM_H
#define PER_CPU_SIM_H



#if windows == 1 
#include <windows.h>

/* 获取CPU核心数量 - 与Linux的nr_cpu_ids对齐 */
static inline unsigned int num_possible_cpus(void) {
    SYSTEM_INFO sysInfo;
    GetSystemInfo(&sysInfo);
    return sysInfo.dwNumberOfProcessors;
}

#define nr_cpu_ids num_possible_cpus()

/* 获取当前CPU编号 - 与Linux的smp_processor_id()对齐 */
static inline unsigned int smp_processor_id(void) {
    PROCESSOR_NUMBER ProcessorNumber;
    GetCurrentProcessorNumberEx(&ProcessorNumber);
    return ProcessorNumber.Number;
}

/* Linux兼容宏 */
#define get_cpu()           smp_processor_id()
#define put_cpu()           do { } while (0)
#define raw_smp_processor_id() smp_processor_id()

#elif linux == 1
// -------------------------------------------------------------------------
// LINUX / GCC / GLIBC 兼容层
// -------------------------------------------------------------------------

#include <unistd.h> // for sysconf
#include <sched.h>  // for sched_getcpu (and likely the fastest way to get CPU ID)

/*
 * 获取CPU核心数量 - 相当于 Linux 内核的 num_possible_cpus/nr_cpu_ids
 * 使用 sysconf(_SC_NPROCESSORS_ONLN) 获取当前在线核心数
 */
static inline unsigned int num_possible_cpus(void) {
    // _SC_NPROCESSORS_ONLN 获取当前在线的处理器数量
    long nprocs = sysconf(_SC_NPROCESSORS_ONLN);
    return (unsigned int)(nprocs > 0 ? nprocs : 1);
}

// 定义 nr_cpu_ids 宏，通常在 Linux 内核中它是一个变量，
// 但在用户态模拟中，我们用一个函数调用来保持兼容。
#define nr_cpu_ids num_possible_cpus()


/*
 * 获取当前CPU编号 - 相当于 Linux 内核的 smp_processor_id()
 * 使用 sched_getcpu()。此函数是 POSIX 标准之外的 GNU 扩展，但非常常见和高效。
 */

#ifdef X86 
static inline uint32_t smp_processor_id(void) 
{
    uint32_t aux;
    __asm__ volatile ("rdtscp\n" 
                      : "=c" (aux) 
                      : : "rax", "rdx");
    return aux & 0xFFF; ;
}
#else 
static inline unsigned int smp_processor_id(void) {
    return (unsigned int)sched_getcpu();
}
#endif



/*
 * Linux 兼容宏：
 * 在用户态，get_cpu() 和 put_cpu() 通常用于禁用抢占和管理 Per-CPU 锁，
 * 但在用户态模拟中，我们仅用于获取 ID。
 */

#define get_cpu()               smp_processor_id()
#define put_cpu()               do { } while (0)
#define raw_smp_processor_id()  smp_processor_id()

#endif


#endif // PER_CPU_SIM_H



