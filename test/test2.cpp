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

// --- 删除了 tc_malloc/free 的声明 ---

static bool allocator_initialized = false;

void initialize_allocators() {
    if (!allocator_initialized) {
        std::cout << "Initializing allocators..." << std::endl;
        int result = this_init();
        if (result != 0) {
            std::cerr << "Failed to initialize this_alloc: " << result << std::endl;
            std::exit(1);
        }
        
        void* test_ptr = this_alloc(64);
        if (test_ptr == nullptr) {
            std::cerr << "this_alloc test failed" << std::endl;
            std::exit(1);
        }
        this_free(test_ptr);
        
        allocator_initialized = true;
        std::cout << "Allocators initialized" << std::endl;
    }
}

void* empty_alloc(size_t size) {
    volatile int j = 0;
    benchmark::DoNotOptimize(j);
    return (void*)0x0; 
}

void empty_free(void* address) {
    volatile int j = 0;
    benchmark::DoNotOptimize(j);
}

void bind_current_thread_to_cpu(int cpu_id) {
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(cpu_id, &cpuset);
    pthread_setaffinity_np(pthread_self(), sizeof(cpu_set_t), &cpuset);
}

void simulate_work_guard(int iterations) {
    for (int i = 0; i < iterations; ++i) {
        volatile int j = 0;
        benchmark::DoNotOptimize(j);
    }
}

void simulate_memory_access(void* ptr, size_t size, std::mt19937_64& rng) {     
    if (!ptr || size == 0) return;
    size = size / 2;
    if (size == 0) size = 1;
    uint64_t magic = rng();
    if (size >= sizeof(uint64_t)) {
        *static_cast<uint64_t*>(ptr) = magic;
    } else {
        memcpy(ptr, &magic, size);
    }
    char buffer[8];
    memcpy(buffer, ptr, std::min(size, sizeof(buffer)));
}

#define ALLOCATOR_BENCHMARK_BODY_PER_CPU(ALLOC_FUNC, FREE_FUNC) \
    do { \
        if (!allocator_initialized && ALLOC_FUNC != empty_alloc && (void*)ALLOC_FUNC != (void*)std::malloc) { \
            state.SkipWithError("Allocator not initialized"); \
            return; \
        } \
        int num_cpus = std::thread::hardware_concurrency(); \
        if (num_cpus > 0) bind_current_thread_to_cpu(state.thread_index() % num_cpus); \
        std::mt19937_64 rng(state.thread_index() + std::chrono::steady_clock::now().time_since_epoch().count()); \
        std::uniform_int_distribution<size_t> dist_small(1, 128), dist_medium(129, 4096), dist_large(4097, 64 * 1024); \
        std::uniform_int_distribution<int> dist_type(0, 99); \
        const int MaxLiveAllocations = 1024; \
        std::vector<std::pair<void*, size_t>> allocated_blocks(MaxLiveAllocations, {nullptr, 0}); \
        int current_live = 0; \
        for (auto _ : state) { \
            simulate_work_guard(50); \
            if (current_live == 0 || (current_live < MaxLiveAllocations && rng() % 100 < 64)) { \
                size_t size; \
                int type = dist_type(rng); \
                if (type < 55) size = dist_small(rng); \
                else if (type < 90) size = dist_medium(rng); \
                else size = dist_large(rng); \
                void* ptr = ALLOC_FUNC(size); \
                if (ptr != nullptr) { \
                    if (ALLOC_FUNC != empty_alloc) { \
                        state.PauseTiming(); \
                        simulate_memory_access(ptr, size, rng); \
                        state.ResumeTiming(); \
                    } \
                    int slot = rng() % MaxLiveAllocations; \
                    if (allocated_blocks[slot].first == nullptr) { \
                        allocated_blocks[slot] = {ptr, size}; \
                        current_live++; \
                    } else { \
                        FREE_FUNC(ptr); \
                    } \
                } \
            } else { \
                int start_slot = rng() % MaxLiveAllocations; \
                for (int i = 0; i < MaxLiveAllocations; ++i) { \
                    int slot = (start_slot + i) % MaxLiveAllocations; \
                    if (allocated_blocks[slot].first != nullptr) { \
                        FREE_FUNC(allocated_blocks[slot].first); \
                        allocated_blocks[slot] = {nullptr, 0}; \
                        current_live--; \
                        break; \
                    } \
                } \
            } \
        } \
        state.PauseTiming(); \
        for (auto& block : allocated_blocks) if (block.first) FREE_FUNC(block.first); \
        state.ResumeTiming(); \
    } while(0)

static void BM_Alloc_PerCPU_Bound(benchmark::State& state) {
    ALLOCATOR_BENCHMARK_BODY_PER_CPU(this_alloc, this_free);
}

// 修改点：直接使用 std::malloc 和 std::free
static void BM_Glibc_Malloc_PerCPU_Bound(benchmark::State& state) {
    ALLOCATOR_BENCHMARK_BODY_PER_CPU(std::malloc, std::free);
}

static void BM_Empty_Baseline(benchmark::State& state) {
    ALLOCATOR_BENCHMARK_BODY_PER_CPU(empty_alloc, empty_free);
}

BENCHMARK(BM_Empty_Baseline)->Threads(1)->Threads(2)->Threads(4)->Threads(8)->Threads(16)->Threads(32)->Threads(48)->Threads(64)->Unit(benchmark::kMicrosecond);
BENCHMARK(BM_Glibc_Malloc_PerCPU_Bound)->Threads(1)->Threads(2)->Threads(4)->Threads(8)->Threads(16)->Threads(32)->Threads(48)->Threads(64)->Unit(benchmark::kMicrosecond);
BENCHMARK(BM_Alloc_PerCPU_Bound)->Threads(1)->Threads(2)->Threads(4)->Threads(8)->Threads(16)->Threads(32)->Threads(48)->Threads(64)->Unit(benchmark::kMicrosecond);

int main(int argc, char** argv) {
    initialize_allocators();
    std::cout << "Testing: this_alloc vs glibc malloc vs baseline" << std::endl;
    ::benchmark::Initialize(&argc, argv);
    ::benchmark::RunSpecifiedBenchmarks();
    return 0;
}