# ccmalloc —— 把 Linux 内核的内存管理搬进用户态

一个 header-only 的 C 用户态内存分配器。设计思路不是“再写一个 malloc”，而是把 Linux 内核里的那一套——按对象大小分层、Per-CPU 缓存、slab、伙伴系统——搬进用户态，用它解决通用分配器在多线程下的锁竞争和分配路径冗长。本科毕业设计项目。

## 三条分配路径

| 对象 | 大小 | 实现 |
| --- | --- | --- |
| 小对象 | ≤ 64 B | 链表空闲块池 + Per-CPU 缓存（`core/memory_pool.h`） |
| 大对象 | 65 B ~ 64 KB | 双位图池 + Per-CPU 缓存（`core/bitmap_memory_pool.h`） |
| 超大对象 | > 64 KB | 伙伴系统，16 KB 页 / 256 GB 逻辑空间（`core/buddy.h`） |

## 几个具体的设计取舍

- **Per-CPU 缓存**：每个 CPU 一份本地缓存，分配和释放优先走本核，绝大多数操作不出单核，跨核同步只在缓存打满/耗尽时发生。
- **O(1) 的 size class 索引**：`config/big_sizes_array.h` 里用位运算直接算下标，不查表、不遍历。
- **分配 / 释放解耦 + 批量回收**：`memory_pool_free` 只把块挂到 `recyle_list`，等池子空了才一次性合并回 `empty_list`——快路径不碰合并逻辑。
- **16 KB 页**（`CONFIG_PAGE_SHIFT = 14`）：256 GB 逻辑空间下，大页能显著压小 `struct page` 数组的内存开销，这是相对 4 KB 页的刻意取舍。

## 性能

在“多线程频繁分配释放、并囤积对象”的负载下，延迟和扩展性优于 glibc 的 ptmalloc2（对比基准见论文第 6 章）。可复现的测试在 `test/`（Google Benchmark），结果可视化在 `memory_allocator_dashboard.html`。

## 构建与运行

依赖：Linux（原生或 WSL）、gcc / g++、GNU make、Google Benchmark。

```bash
make test1   # 随机大小分配 + 立即释放
make test2   # 混合负载（含存活对象）
```

## 使用

```c
extern int   this_init(void);
extern void* this_alloc(size_t size);
extern void  this_free(void* address);

int main(void) {
    this_init();
    void* p = this_alloc(128);
    this_free(p);
    return 0;
}
```

## 目录

```
core/    分配器核心（header-only）
config/  尺寸表、页表配置及生成脚本
port/    mmap / spinlock / atomic / per-cpu 平台层
test/    基准测试
```

## 说明

实验性毕设项目，没有经过生产级测试与安全审计，不建议直接用于生产环境。
