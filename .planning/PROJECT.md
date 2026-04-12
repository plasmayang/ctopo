# ctopo

## What This Is

C++20 header-only TDA (Topology Data Analysis) 库，以插件包形式面向商业/开源 CAx 内核 provider，赋予即插即用的 SOTA TDA 能力。采用 runtime 决策模型，博采众长——数据驱动算法选择，而非 compile-time 固化单一方案。

## Core Value

让 CAx 几何内核获得生产级 TDA 能力——形状识别、特征提取、网格分析——以 header-only 形式交付，零依赖，MIT 授权。

## Requirements

### Validated

(None yet — ship to validate)

### Active

- [ ] Runtime 算法决策框架：调用决策函数选择优势算法
- [ ] 0维/1维 PH 高效实现（优化方向）
- [ ] 高维 PH 正确性保证
- [ ] 形状识别场景支持
- [ ] 特征提取场景支持
- [ ] 网格分析场景支持
- [ ] OCCT 集成 demo（MVP）
- [ ] Header-only 交付形式
- [ ] ABI 稳定性与长期兼容性保证

### Out of Scope

- 独立可视化工具 — 集成方负责渲染
- 分布式计算 — 单机优化优先
- 非欧几里得空间支持 — 聚焦欧式度量

## Context

- 目标集成 OCCT (Open CASCADE Technology) 内核作为首个落地 demo
- 参考 SOTA: Ripser, GUDHI, Hera, DIPHA 等，逐一分析各家长短
- 自身定位：不做重复造轮子，做算法层面的博采众长与整合超越

## Constraints

- **License**: MIT — 商业友好
- **ABI**: 长期稳定性保证，面向插件生态
- **C++ 标准**: C++20 mandatory
- **Header-only**: 零外部依赖，集成方无额外构建负担

## Key Decisions

| Decision | Rationale | Outcome |
|----------|-----------|---------|
| Header-only 交付 | 零依赖，即插即用，ABI 稳定性需要 | — Pending |
| Runtime 决策模型 | 博采众长，数据/场景驱动算法选择，不在编译时固化 | — Pending |
| MIT License | 商业/开源 CAx 厂商均可用 | — Pending |
| C++20 mandatory | Concepts, ranges, coroutines 等语言特性支撑 modern API | — Pending |
| 构建系统 | 待研究 Ripser/GUDHI 等主流方案后决策 | — Pending |
| 内存分配策略 | 待研究后决策（std::allocator vs custom） | — Pending |
| 并行策略 | 待研究后决策（std::thread vs task-based） | — Pending |

## Evolution

This document evolves at phase transitions and milestone boundaries.

**After each phase transition** (via `/gsd-transition`):
1. Requirements invalidated? → Move to Out of Scope with reason
2. Requirements validated? → Move to Validated with phase reference
3. New requirements emerged? → Add to Active
4. Decisions to log? → Add to Key Decisions
5. "What This Is" still accurate? → Update if drifted

**After each milestone** (via `/gsd-complete-milestone`):
1. Full review of all sections
2. Core Value check — still the right priority?
3. Audit Out of Scope — reasons still valid?
4. Update Context with current state

---
*Last updated: 2026-04-12 after initialization*
