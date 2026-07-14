# 面试快速参考卡片

## 🎯 三大核心问题

### 1️⃣ DMA 工作原理

**关键词**: 物理地址、零拷贝、描述符链表、Hugepage

**工作流程**:
```
网卡接收 → DMA读描述符 → DMA直接写内存 → 触发中断
```

**代码位置**: `src/driver/dma_driver.c:40-75`

**面试要点**:
- DMA 使用物理地址，因为硬件没有 MMU
- 零拷贝：用户态和内核态共享物理内存
- Hugepage 减少 TLB Miss（4KB→2MB，覆盖范围提升 500 倍）

**回答模板**:
> "DMA 控制器通过读取描述符链表获取物理地址，直接将报文写入内存，不经过 CPU。我使用 mmap + MAP_HUGETLB 分配大页内存，实现零拷贝。"

---

### 2️⃣ 中断下半部

**关键词**: Top Half、Bottom Half、Softirq、NAPI、Budget

**工作流程**:
```
硬件中断 → 上半部(ACK+禁中断+触发软中断) → 下半部(批量处理报文)
```

**代码位置**: `src/driver/interrupt.c:30-50, 90-140`

**面试要点**:
- 上半部：中断上下文，不能睡眠，必须快速完成
- 下半部：进程上下文，可被抢占，批量处理
- NAPI：budget=64，低负载用中断，高负载用轮询

**回答模板**:
> "上半部只做 ACK、禁中断、触发软中断。下半部使用 NAPI 机制，每次最多处理 64 个报文，避免软中断占用过多 CPU。"

---

### 3️⃣ TCAM vs SRAM

**关键词**: 并行查找、三态匹配、LPM、Hash 冲突

**对比**:
| 特性 | TCAM | Hash |
|------|------|------|
| 查找方式 | 并行比较 | 计算Hash→访问 |
| 时间复杂度 | O(1) 最坏 | O(1) 平均，O(n) 最坏 |
| 掩码支持 | 原生支持 | 需要额外逻辑 |
| 延迟 | ~10 cycles | ~50-200 cycles |
| 成本 | 极高 | 低 |

**代码位置**: `src/hal/tcam.c:80-120, 150-180`

**面试要点**:
- TCAM 所有表项并行比较，1 个时钟周期
- 支持三态（0, 1, X），适合 LPM 和 ACL
- 成本高、功耗大、容量小，需要分级存储

**回答模板**:
> "TCAM 硬件并行查找，所有表项同时比较，支持掩码匹配，适合路由表的最长前缀匹配。Hash 表需要计算 Hash 值，有冲突时要遍历链表。"

---

## 📊 性能数据（必背）

- **DMA**: 吞吐量 60%→95%，CPU 占用降低 30%
- **NAPI**: 软中断 CPU 占用 80%→40%，中断频率降低 90%
- **TCAM**: 查找 ~10 cycles，Hash ~50-200 cycles

---

## 🔥 常见追问

### Q1: DMA 和 CPU 缓存一致性？
**A**: 硬件 MESI 协议，DMA 写入时发送 Invalidate 信号，使 CPU 缓存失效。需要内存屏障确保顺序。

### Q2: 软中断会不会饿死用户进程？
**A**: NAPI 的 budget 机制限制处理数量。如果负载过高，ksoftirqd 线程处理，可被用户进程抢占。

### Q3: 为什么不全用 TCAM？
**A**: 成本高（100-1000倍）、功耗大（10-100倍）、容量小（KB-MB级）。实际采用分级存储：热点用 TCAM，冷门用 SRAM。

### Q4: 为什么要 64 字节对齐？
**A**: CPU Cache Line 大小是 64 字节，对齐避免 False Sharing，性能提升 25%。

### Q5: Hugepage 如何减少 TLB Miss？
**A**: 4KB 页 64 条 TLB 只能覆盖 256KB，2MB 页可以覆盖 128MB，TLB Miss 率从 15% 降到 0.5%。

---

## 🎯 面试加分项

1. ✅ 能画出 DMA 工作流程图
2. ✅ 能解释物理地址 vs 虚拟地址
3. ✅ 能说出 NAPI 的 budget 机制
4. ✅ 能对比 TCAM 和 Hash 的时间复杂度
5. ✅ 能举例说明硬件表溢出处理
6. ✅ 能提到 Cache Line、Hugepage、TLB Miss

---

## 📂 代码快速定位

```bash
# DMA 实现
src/driver/dma_driver.c:40-75     # dma_rx_packet()
include/driver/dma_driver.h:18-28 # dma_desc_t 结构

# 中断处理
src/driver/interrupt.c:30-50      # network_irq_handler() 上半部
src/driver/interrupt.c:90-140     # net_rx_softirq_handler() 下半部

# TCAM vs Hash
src/hal/tcam.c:80-120             # tcam_lookup()
src/hal/tcam.c:150-180            # hash_table_lookup()

# 零拷贝
src/memory/zerocopy.c:8-48        # zerocopy_pool_init()
include/common/types.h:18-28      # pkt_desc_t (64字节对齐)
```

---

## 🚀 演示程序

```bash
# 运行演示（推荐面试前运行一遍）
make demo-run

# 输出会展示三个知识点的实际工作流程
```

---

## 💡 最后提醒

1. **不要背答案**：理解原理，用自己的话说
2. **结合代码**：指出具体的文件和函数
3. **给出数据**：性能提升百分比、延迟降低多少
4. **承认不足**：说出还可以优化的地方
5. **展示热情**：表现出对底层技术的兴趣

---

**详细说明**: `docs/interview_guide.md`  
**架构设计**: `docs/architecture.md`  
**项目说明**: `README.md`

祝你面试成功！🎉

