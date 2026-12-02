#include <benchmark/benchmark.h>
#include <cstdlib>
#include <vector>
#include <random>
#include <chrono>
#include <algorithm>
#include <thread>
#include <pthread.h>
#include <iostream>
#include <cstring>

extern "C" int this_init();
extern "C" void* this_alloc(size_t size);
extern "C" void this_free(void* address);

static bool allocator_initialized = false;

/**
 * 初始化本项目分配器
 */
void initialize_allocators() {
    if (!allocator_initialized) {
        std::cout << "Initializing project allocator..." << std::endl;

        int result = this_init();
        if (result != 0) {
            std::cerr << "Failed to initialize project allocator: " << result << std::endl;
            std::exit(1);
        }

        void* test_ptr = this_alloc(64);
        if (test_ptr == nullptr) {
            std::cerr << "Project allocator self-test failed" << std::endl;
            std::exit(1);
        }
        this_free(test_ptr);

        allocator_initialized = true;
        std::cout << "Project allocator initialized" << std::endl;
    }
}

/**
 * 本项目分配器包装
 */
void* project_malloc(size_t size) {
    return this_alloc(size);
}

void project_free(void* ptr) {
    this_free(ptr);
}

/**
 * ptmalloc2 包装（glibc malloc/free）
 */
void* ptmalloc2_malloc(size_t size) {
    return std::malloc(size);
}

void ptmalloc2_free(void* ptr) {
    std::free(ptr);
}

/**
 * 空基线
 */
void* empty_alloc(size_t size) {
    (void)size;
    volatile int j = 0;
    benchmark::DoNotOptimize(j);
    return nullptr;
}

void empty_free(void* ptr) {
    (void)ptr;
    volatile int j = 0;
    benchmark::DoNotOptimize(j);
}

/**
 * 线程绑核
 */
void bind_current_thread_to_cpu(int cpu_id) {
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(cpu_id, &cpuset);
    pthread_setaffinity_np(pthread_self(), sizeof(cpu_set_t), &cpuset);
}

/**
 * 少量空转，避免测试过于理想化
 */
void simulate_work_guard(int iterations) {
    for (int i = 0; i < iterations; ++i) {
        volatile int j = 0;
        benchmark::DoNotOptimize(j);
    }
}

/**
 * 对已分配内存做轻量访问，防止被编译器优化
 * 此部分应放在 PauseTiming/ResumeTiming 之间，不计入测量时间
 */
void simulate_memory_access(void* ptr, size_t size, std::mt19937_64& rng) {
    if (!ptr || size == 0) return;

    size = size / 2;
    if (size == 0) size = 1;

    uint64_t magic = rng();
    if (size >= sizeof(uint64_t)) {
        *static_cast<uint64_t*>(ptr) = magic;
    } else {
        std::memcpy(ptr, &magic, size);
    }

    char buffer[8];
    std::memcpy(buffer, ptr, std::min(size, sizeof(buffer)));
    benchmark::DoNotOptimize(buffer);
}

/**
 * 场景一：
 * 随机分配 + 立即释放
 * 不维护存活对象集合
 * 80% 小对象：1B ~ 2KB
 * 20% 大对象：2049B ~ 64KB
 */
#define RANDOM_ALLOC_FREE_IMMEDIATE_BODY(ALLOC_FUNC, FREE_FUNC)                     \
    do {                                                                            \
        if (!allocator_initialized &&                                               \
            (void*)ALLOC_FUNC != (void*)ptmalloc2_malloc &&                         \
            (void*)ALLOC_FUNC != (void*)empty_alloc) {                              \
            state.SkipWithError("Project allocator not initialized");               \
            return;                                                                 \
        }                                                                           \
                                                                                    \
        int num_cpus = std::thread::hardware_concurrency();                         \
        if (num_cpus > 0) {                                                         \
            bind_current_thread_to_cpu(state.thread_index() % num_cpus);            \
        }                                                                           \
                                                                                    \
        std::mt19937_64 rng(                                                        \
            state.thread_index() +                                                  \
            std::chrono::steady_clock::now().time_since_epoch().count()             \
        );                                                                          \
                                                                                    \
        std::uniform_int_distribution<size_t> dist_small(1, 2048);                 \
        std::uniform_int_distribution<size_t> dist_large(2049, 64 * 1024);         \
        std::uniform_int_distribution<int> dist_type(0, 99);                       \
                                                                                    \
        for (auto _ : state) {                                                      \
            simulate_work_guard(50);                                                \
                                                                                    \
            size_t size;                                                            \
            int type = dist_type(rng);                                              \
                                                                                    \
            if (type < 80) {                                                        \
                size = dist_small(rng);                                             \
            } else {                                                                \
                size = dist_large(rng);                                             \
            }                                                                       \
                                                                                    \
            void* ptr = ALLOC_FUNC(size);                                           \
                                                                                    \
            if (ptr != nullptr) {                                                   \
                if ((void*)ALLOC_FUNC != (void*)empty_alloc) {                      \
                    state.PauseTiming();                                            \
                    simulate_memory_access(ptr, size, rng);                         \
                    state.ResumeTiming();                                           \
                }                                                                   \
                FREE_FUNC(ptr);                                                     \
            }                                                                       \
        }                                                                           \
    } while (0)

/**
 * 本项目分配器测试
 */
static void BM_Alloc_PerCPU_Bound(benchmark::State& state) {
    RANDOM_ALLOC_FREE_IMMEDIATE_BODY(project_malloc, project_free);
}

/**
 * ptmalloc2 测试
 */
static void BM_Glibc_Malloc_PerCPU_Bound(benchmark::State& state) {
    RANDOM_ALLOC_FREE_IMMEDIATE_BODY(ptmalloc2_malloc, ptmalloc2_free);
}
/**
 * 空基线测试
 */
static void BM_Empty_Baseline(benchmark::State& state) {
    RANDOM_ALLOC_FREE_IMMEDIATE_BODY(empty_alloc, empty_free);
}

/**
 * 注册测试
 */
BENCHMARK(BM_Empty_Baseline)
    ->Threads(1)->Threads(2)->Threads(4)->Threads(8)
    ->Threads(16)->Threads(32)->Threads(48)->Threads(64)
    ->Unit(benchmark::kMicrosecond);

BENCHMARK(BM_Glibc_Malloc_PerCPU_Bound)
    ->Threads(1)->Threads(2)->Threads(4)->Threads(8)
    ->Threads(16)->Threads(32)->Threads(48)->Threads(64)
    ->Unit(benchmark::kMicrosecond);

BENCHMARK(BM_Alloc_PerCPU_Bound)
    ->Threads(1)->Threads(2)->Threads(4)->Threads(8)
    ->Threads(16)->Threads(32)->Threads(48)->Threads(64)
    ->Unit(benchmark::kMicrosecond);

int main(int argc, char** argv) {
    initialize_allocators();

    std::cout << "Scenario 1: Random allocation and immediate free" << std::endl;
    std::cout << "Workload: 80% small objects (1B-2KB), 20% large objects (2049B-64KB)" << std::endl;
    std::cout << "Comparing: Project Allocator vs ptmalloc2 vs Empty Baseline" << std::endl;

    ::benchmark::Initialize(&argc, argv);
    ::benchmark::RunSpecifiedBenchmarks();
    return 0;
}