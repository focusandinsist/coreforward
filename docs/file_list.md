# CoreForward 项目文件清单

## 📁 完整目录结构

```
coreforward/
├── README.md                          # 项目主文档（已更新）
├── Makefile                           # 编译脚本（支持 demo）
│
├── docs/                              # 文档目录
│   ├── readme.md                      # 原始需求文档
│   ├── architecture.md                # 架构设计文档
│   ├── interview_guide.md             # 🔥 面试核心知识点详解（最重要）
│   ├── quick_reference.md             # 面试快速参考卡片
│   └── summary.md                     # 项目总结文档
│
├── include/                           # 头文件目录
│   ├── common/
│   │   └── types.h                    # 基础类型定义（64字节对齐）
│   ├── driver/
│   │   ├── dma_driver.h               # DMA 驱动接口
│   │   └── interrupt.h                # 中断处理接口
│   ├── forward/
│   │   └── engine.h                   # 转发引擎接口
│   ├── hal/
│   │   ├── hal_interface.h            # HAL 接口定义
│   │   └── tcam.h                     # TCAM 和 Hash 表接口
│   ├── lockless/
│   │   └── queue.h                    # 无锁队列接口
│   └── memory/
│       └── zerocopy.h                 # 零拷贝内存管理接口
│
└── src/                               # 源文件目录
    ├── main.c                         # 主程序
    ├── demo_interview.c               # 🎯 面试知识点演示程序
    ├── driver/
    │   ├── dma_driver.c               # 🔥 DMA 驱动实现（问题1）
    │   └── interrupt.c                # 🔥 中断处理实现（问题2）
    ├── forward/
    │   └── engine.c                   # 转发引擎实现
    ├── hal/
    │   ├── hal_core.c                 # HAL 核心实现
    │   ├── hal_broadcom.c             # Broadcom 驱动实现
    │   └── tcam.c                     # 🔥 TCAM 和 Hash 表实现（问题3）
    ├── lockless/
    │   └── queue.c                    # 无锁队列实现
    └── memory/
        └── zerocopy.c                 # 零拷贝内存管理实现
```

## 🎯 核心文件说明

### 面试必读文档（按优先级）

1. **`docs/interview_guide.md`** ⭐⭐⭐⭐⭐
   - 三个核心问题的详细解答
   - 代码位置和关键函数说明
   - 面试回答模板
   - 常见"坑"和应对策略
   - 深度技术细节
   - **面试前必读！**

2. **`docs/quick_reference.md`** ⭐⭐⭐⭐⭐
   - 面试快速参考卡片
   - 三大核心问题速查
   - 性能数据必背
   - 常见追问和回答
   - **面试前 1 小时突击用**

3. **`docs/summary.md`** ⭐⭐⭐⭐
   - 项目总结文档
   - 知识点覆盖情况
   - 面试准备建议
   - 自查清单

4. **`docs/architecture.md`** ⭐⭐⭐
   - 架构设计文档
   - 整体架构图
   - 核心模块说明

5. **`README.md`** ⭐⭐⭐
   - 项目主文档
   - 快速开始指南
   - 面试准备清单

### 核心代码文件（按知识点）

#### 问题 1：DMA 工作原理

| 文件 | 关键函数 | 行数 | 说明 |
|------|---------|------|------|
| `src/driver/dma_driver.c` | `dma_rx_packet()` | 40-75 | DMA 接收报文（核心） |
| `src/driver/dma_driver.c` | `dma_controller_init()` | 15-38 | 初始化 DMA 描述符链表 |
| `src/driver/dma_driver.c` | `dma_fetch_packet()` | 80-100 | CPU 从 DMA 环取报文 |
| `include/driver/dma_driver.h` | `dma_desc_t` | 18-28 | DMA 描述符结构 |
| `src/memory/zerocopy.c` | `zerocopy_pool_init()` | 8-48 | 零拷贝内存池初始化 |
| `src/memory/zerocopy.c` | `ring_buffer_init()` | 58-81 | 环形缓冲区初始化 |

#### 问题 2：中断下半部

| 文件 | 关键函数 | 行数 | 说明 |
|------|---------|------|------|
| `src/driver/interrupt.c` | `network_irq_handler()` | 30-50 | 硬件中断上半部（核心） |
| `src/driver/interrupt.c` | `net_rx_softirq_handler()` | 90-140 | 软中断下半部（核心） |
| `src/driver/interrupt.c` | `raise_softirq()` | 60-70 | 触发软中断 |
| `src/driver/interrupt.c` | `softirq_thread()` | 70-90 | 软中断处理线程 |

#### 问题 3：TCAM vs SRAM

| 文件 | 关键函数 | 行数 | 说明 |
|------|---------|------|------|
| `src/hal/tcam.c` | `tcam_lookup()` | 80-120 | TCAM 并行查找（核心） |
| `src/hal/tcam.c` | `hash_table_lookup()` | 150-180 | Hash 表查找（核心） |
| `src/hal/tcam.c` | `tcam_add_entry()` | 50-70 | 添加 TCAM 表项 |
| `src/hal/tcam.c` | `hash_table_add()` | 130-150 | 添加 Hash 表项 |
| `src/hal/hal_broadcom.c` | `broadcom_handle_overflow()` | 108-112 | 硬件表溢出处理 |

### 演示程序

| 文件 | 说明 |
|------|------|
| `src/demo_interview.c` | 面试知识点演示程序，展示三个核心问题的实际工作流程 |

## 🚀 快速使用指南

### 编译

```bash
# 编译所有程序
make

# 只编译演示程序
make demo

# 清理
make clean
```

### 运行

```bash
# 运行演示程序（推荐）
make demo-run

# 运行主程序
make run
```

### 查看文档

```bash
# 面试核心知识点（最重要）
cat docs/interview_guide.md

# 快速参考卡片
cat docs/quick_reference.md

# 项目总结
cat docs/summary.md
```

## 📊 文件统计

### 代码文件
- **头文件**: 9 个
- **源文件**: 10 个
- **总代码量**: ~2000 行

### 文档文件
- **文档数量**: 5 个
- **总文档量**: ~1500 行

### 核心函数
- **DMA 相关**: 6 个
- **中断相关**: 5 个
- **TCAM 相关**: 8 个
- **总计**: 30+ 个

## 🎯 面试准备路径

### 路径 1：快速突击（2 小时）

1. 阅读 `docs/quick_reference.md`（15 分钟）
2. 运行 `make demo-run`（5 分钟）
3. 阅读 `docs/interview_guide.md` 的三个核心问题（1 小时）
4. 浏览核心代码文件（30 分钟）
5. 练习回答问题（10 分钟）

### 路径 2：深度准备（6 小时）

1. 阅读 `README.md`（15 分钟）
2. 阅读 `docs/summary.md`（30 分钟）
3. 阅读 `docs/interview_guide.md` 完整版（2 小时）
4. 阅读 `docs/architecture.md`（30 分钟）
5. 阅读所有核心代码文件（2 小时）
6. 运行演示程序并理解输出（15 分钟）
7. 练习画流程图和回答问题（30 分钟）

### 路径 3：完全掌握（2 天）

1. 完成路径 2 的所有内容
2. 理解所有代码实现细节
3. 能够修改和扩展代码
4. 能够回答所有追问
5. 能够讨论优化方向

## ✅ 知识点覆盖检查

### DMA 工作原理 ✅
- [x] DMA 描述符链表
- [x] 物理地址 vs 虚拟地址
- [x] 零拷贝实现
- [x] Hugepage 大页内存
- [x] 环形缓冲区
- [x] Cache Coherency

### 中断下半部 ✅
- [x] 硬件中断（Top Half）
- [x] 软中断（Bottom Half）
- [x] NAPI 机制
- [x] Budget 预算机制
- [x] 中断亲和性
- [x] ksoftirqd 线程

### TCAM vs SRAM ✅
- [x] TCAM 并行查找
- [x] 三态匹配（0, 1, X）
- [x] 最长前缀匹配（LPM）
- [x] Hash 表实现
- [x] Hash 冲突处理
- [x] 硬件表溢出处理

## 🔥 重点提醒

### 面试前必做

1. ✅ 运行 `make demo-run` 看实际效果
2. ✅ 阅读 `docs/interview_guide.md`
3. ✅ 记住关键性能数据
4. ✅ 能指出核心代码位置

### 面试中必说

1. ✅ 结合代码说明实现
2. ✅ 给出性能提升数据
3. ✅ 画出工作流程图
4. ✅ 说明优化方向

### 面试后总结

1. ✅ 记录被问到的问题
2. ✅ 总结回答不好的地方
3. ✅ 补充相关知识点

---

**祝你面试成功！** 🎉

**核心文档**: `docs/interview_guide.md`  
**快速参考**: `docs/quick_reference.md`  
**演示程序**: `make demo-run`

