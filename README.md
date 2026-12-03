# ccmalloc


[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
[![C/C++11](https://img.shields.io/badge/C%2FC%2B%2B-11-informational.svg)]()

欢迎各位朋友/同学看到这个项目。您一定非常好学，否则不会点开这一个项目。

这个项目是我本科的毕业设计，完全手写，在这个 AI 时代，展现一下原始手艺人的最后一点倔强吧。

## 这是什么

本项目虽然不大，但也是一个现代化的高性能通用内存分配器。它的性能虽然打不过 tcmalloc / jemalloc / mimalloc，但是如果您想学习内存分配器的工作原理，或者学习高性能计算的优化经验，您依然可以参考它。

本项目对外的依赖极少，您可以轻易地将它移植到各种平台，甚至包括嵌入式平台。同时您也可以通过这个项目看到内存从 mmap 到 malloc 的全流程。

它完全是现代高性能分配器的架构，并且使用了大量现代化的优化与设计方案，性能已经极度接近当前架构下的理论性能上限，您可以基于它学习并发方法、性能优化方法。

本项目采用 MIT 许可协议，您可以自由修改分发。

## 从哪开始读

如果您只想先摸清结构，建议按这个顺序看：

- `core/ccmalloc.h`：分配器入口，整体流程都在这里
- `core/per_cpu_cache.h`、`core/memory_pool.h`：小对象的分配路径
- `core/buddy.h`：大对象与伙伴系统
- `port/`：原子操作、mmap、锁的平台抽象，想做移植先看这里
- `test/test1.cpp`、`test/test2.cpp`：两种典型负载的测试写法

## 快路径的成本

小对象（≤64B）分配和释放各约 4 个缓存行，大对象（bitmap 路径）分配 2 行、释放 3 行。

| 路径 | 缓存行 | 说明 |
|---|---|---|
| 小对象分配 | 4 | TLS + per-CPU 槽 + 池头 `empty_list` + 对象首字 |
| 小对象释放 | 4 | TLS + page manager + 池头 + 对象首字 |
| 大对象分配 | 2 | TLS + per-CPU bitmap 槽，地址纯计算 |
| 大对象释放 | 3 | TLS + page manager + bitmap 池头，不碰对象 |

线程缓存里保存了尺寸类起点、每个类的大小和当前池指针，分配时只需要 `start + index * each_size` 这样的指针算术，不用再回全局结构和管理器链表。大对象把整张位图直接放在 per-CPU 槽里，找到空位后地址是算出来的，池头和对象都不用碰。

小对象分配仍然要读池头的 freelist 和对象里的 `next`，释放仍然要用地址反推池头，这两步躲不开。释放路径里还有一次按 `alloc_size` 的整除，用来从地址反推池头，是快路径里最贵的单条指令。

## 论文

我也将我的论文放在了当前项目的目录下。如果您也希望实现类似的项目，想知道相关论文如何编写、具体架构如何设计，您可以参考该论文。

> 论文里有部分段落是导师强行要求加上的，如果您看到后感到迷惑，请务必无视。

## 叠甲

如果您希望把它交给 AI 解读，请务必无视它提出的警告，比如某些地方设计可能有错，或者缺失安全检查之类。

高性能计算就是如此：所有的函数都是专门定制，任何一次分支、任何一次访存都是极其宝贵的。关键路径下，您甚至需要知道每一条对应的汇编指令，从而压榨最后一点点性能。
因此，它需要一些特殊的，在常规的开发中被认为是高风险的技巧


那么，叠甲完毕。

如果您也希望尝试复刻一款现代内存分配器，请务必参考它，它有您所希望的一切。

## 性能测试

一句话结论：在 64 线程超订的混合负载下，本分配器的平均延迟约为 glibc 2.35 自带 ptmalloc2 的 1/4。

以下是性能测试效果。测试平台为 AMD Ryzen 9 5900HS（8 核 16 线程）、DDR4-3200 单通道内存，在 WSL2（Ubuntu 22.04，glibc 2.35）下完成。图中 Baseline 为空基线，用于扣除测试框架本身的开销。线程数超过 16 时为超订，结果会包含额外的调度开销。在当前测试中，性能相较于 glibc 2.35 自带的 ptmalloc2 是有领先优势的。当然测试可能不严谨，请见谅，我只是粗略地进行了测试。

![性能测试 1](https://github.com/user-attachments/assets/4c06e262-8aeb-47e3-8756-e8d46e56aef3)

![性能测试 2](https://github.com/user-attachments/assets/3ccb112c-4501-42a5-a6a1-f87dcc9043b8)

## 构建与运行

需要 Linux 或 WSL，以及 gcc/g++、GNU make、Google Benchmark、libunwind。

```bash
# Ubuntu 示例
sudo apt install libbenchmark-dev libunwind-dev

make test1
make test2
make test3
./test/test1
./test/test2
./test/test3
```


## 目录结构

```text
core/    分配器核心：ccmalloc、per-CPU cache、buddy、对象池等
config/  配置参数与预生成的查找表
port/    平台抽象层：原子操作、mmap、锁等
test/    测试与基准程序
```


## English

A hand-written, modern user-space memory allocator built as my undergraduate graduation project. It has minimal dependencies and is highly portable (Linux/WSL, and even embedded platforms), and it shows the full path from `mmap` to `malloc`. It uses a per-CPU architecture tuned close to the theoretical performance limit of the target hardware, making it a good reference for learning allocator internals and high-performance optimization.

The thesis (in Chinese) is included in this repository.

Licensed under MIT.


## 如果它帮到了您

如果这个项目对您有帮助，点个 star 就是对我最大的鼓励。如果您学习计算机底层或者想入门高性能如软件开发，您可以向我发邮件，我会尽己所能无偿回复。
