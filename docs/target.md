# CoreForward

基于多核架构的 Comware 转发层性能优化与驱动解耦项目。
https://aws.amazon.com/cn/blogs/china/kernel-bypass-network-optimization-basics-on-aws/
https://cloud.tencent.com/developer/article/1198333

## 🎯 项目特点
这个项目是虚构的，虚构为：项目为26岁青年，5年开发，在新华三1年工作经验时，在新华三开发的。做的是comware 操作系统的路由功能开发。
本项目专为**跳槽**设计，完整覆盖以下核心知识点：

### 1. DMA 工作原理
- 零拷贝报文接收机制
- DMA 描述符链表管理
- 物理地址映射与大页内存优化
- **代码位置**: `src/driver/dma_driver.c`

### 2. 中断下半部（Bottom Half）
- 硬件中断（Top Half）快速处理
- 软中断（Soft IRQ）批量处理
- NAPI 机制实现
- **代码位置**: `src/driver/interrupt.c`

### 3. TCAM vs SRAM
- 硬件 TCAM 并行查找
- 软件 Hash 表对比
- 最长前缀匹配（LPM）
- 硬件表溢出处理
- **代码位置**: `src/hal/tcam.c`

## 📁 项目结构

```
coreforward/
├── include/              # 头文件
│   ├── common/          # 基础类型定义
│   ├── driver/          # DMA 和中断驱动
│   ├── forward/         # 转发引擎
│   ├── hal/             # 硬件抽象层（TCAM）
│   ├── lockless/        # 无锁队列
│   └── memory/          # 零拷贝内存管理
├── src/                 # 源文件
│   ├── driver/          # DMA 和中断实现
│   ├── forward/         # 转发引擎实现
│   ├── hal/             # HAL 和 TCAM 实现
│   ├── lockless/        # 无锁队列实现
│   ├── memory/          # 零拷贝实现
│   ├── main.c           # 主程序
│   └── demo_interview.c # 面试知识点演示
├── docs/
│   ├── readme.md        # 项目需求文档
│   ├── architecture.md  # 架构设计文档
│   └── interview_guide.md  # 🔥 面试核心知识点详解
└── Makefile             # 编译脚本
```

## 🚀 快速开始

### 编译

```bash
# 编译所有程序
make

# 只编译演示程序
make demo

# 清理
make clean
```

### 运行演示程序（推荐）

```bash
# 运行面试知识点演示
make demo-run

# 或直接运行
./demo_interview
```

**演示程序会展示**：
1. DMA 如何不经过 CPU 直接写入内存
2. 中断上半部和下半部的工作流程
3. TCAM 和 Hash 表的性能对比

### 运行主程序

```bash
make run
```

## 📚 面试准备

### 必读文档

**`docs/interview_guide.md`** - 这是最重要的文档！

包含：
- ✅ 三个核心问题的详细解答
- ✅ 代码位置和关键函数说明
- ✅ 面试回答模板
- ✅ 常见"坑"和应对策略
- ✅ 性能数据和对比
- ✅ 深度技术细节（高级面试）

### 知识点速查

| 问题 | 核心文件 | 关键函数 |
|------|---------|---------|
| DMA 工作原理 | `src/driver/dma_driver.c` | `dma_rx_packet()` |
| 中断下半部 | `src/driver/interrupt.c` | `net_rx_softirq_handler()` |
| TCAM vs SRAM | `src/hal/tcam.c` | `tcam_lookup()` vs `hash_table_lookup()` |

### 面试前自查

- [ ] 能画出 DMA 工作流程图
- [ ] 能解释物理地址 vs 虚拟地址
- [ ] 能说出中断上半部和下半部的区别
- [ ] 能解释 NAPI 的 budget 机制
- [ ] 能对比 TCAM 和 Hash 的时间复杂度
- [ ] 能举例说明硬件表溢出的处理策略

## 🔧 核心技术

### 零拷贝（Zero-Copy）
- DMA 直接映射
- Hugepage 大页内存
- 环形缓冲区（Ring Buffer）

### 无锁并发（Lock-Free）
- Michael-Scott 无锁队列
- RCU 读写保护
- 原子操作（CAS）

### 硬件抽象层（HAL）
- 统一的芯片接口
- Broadcom 驱动示例
- TCAM 硬件查表

### 多核优化
- CPU 亲和性绑定
- 64 字节缓存行对齐
- 流哈希计算

## 📊 性能数据

### DMA vs 传统拷贝
- 吞吐量提升：60% → 95% 线速
- CPU 占用降低：30%

### 中断优化（NAPI）
- 软中断 CPU 占用：80% → 40%
- 中断频率降低：90%

### TCAM vs Hash
- TCAM 查找：~10 cycles
- Hash 查找（无冲突）：~50 cycles
- Hash 查找（有冲突）：~200 cycles

## 🎤 面试回答示例

### DMA 工作原理

> "在我的项目中，我实现了基于 DMA 的零拷贝报文接收机制。DMA 控制器通过读取描述符链表，获取目标内存的物理地址，然后直接将网卡接收到的报文写入内存，整个过程不经过 CPU。
>
> 关键点在于使用物理地址而非虚拟地址，因为 DMA 是硬件，没有 MMU。我通过 `mmap` 和 `MAP_HUGETLB` 分配大页内存，减少 TLB Miss。用户态和内核态共享同一块物理内存，实现零拷贝。
>
> 代码在 `src/driver/dma_driver.c` 的 `dma_rx_packet()` 函数中。"

更多回答模板请查看 `docs/interview_guide.md`。

## 🛠️ 开发环境

- **操作系统**: Linux（推荐 Ubuntu 20.04+）
- **编译器**: GCC 7.0+
- **依赖**: pthread

## 📖 参考资料

- 《Understanding the Linux Kernel》- 第 4 章（中断和异常）
- 《Linux Device Drivers》- 第 10 章（中断处理）
- Intel 64 and IA-32 Architectures Software Developer's Manual

## 🤝 贡献

本项目专为面试准备设计，欢迎提出改进建议。

## 📄 许可证

MIT License

---

**祝你面试成功！** 🎉

如有问题，请查看 `docs/interview_guide.md` 获取详细说明。
