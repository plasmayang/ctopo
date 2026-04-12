# Requirements: ctopo

**Defined:** 2026-04-12
**Core Value:** 让 CAx 几何内核获得生产级 TDA 能力——形状识别、特征提取、网格分析——以 header-only 形式交付，零依赖，MIT 授权。

## v1 Requirements

### Foundation

- [ ] **FOUND-01**: C++20 concepts 定义所有核心抽象（FiltrationConcept, HomologyEngineConcept, DispatchPolicyConcept）
- [ ] **FOUND-02**: Opaque handle 类型（不暴露原始索引）供外部 API 使用
- [ ] **FOUND-03**: Versioned namespace 策略（ctopo::v1）避免 DSO 边界 ODR 冲突
- [ ] **FOUND-04**: Pimpl 模式用于外部可见实体，消除模板实例化 ODR 风险
- [ ] **FOUND-05**: CMake INTERFACE library 配置，支持 find_package() 和子模块集成
- [ ] **FOUND-06**: std::pmr 内存分配器基础设施（synchronized_pool_resource, monotonic_buffer_resource）
- [ ] **FOUND-07**: OCCT adapter 骨架（TopoDS_Shape → PointCloud 转换接口）

### Core Algorithm

- [ ] **CORE-01**: VietorisRips filtration 实现（距离过滤，适用于点云数据）
- [ ] **CORE-02**: Lower-star filtration 实现（适用于 CAD 网格，几何有意义）
- [ ] **CORE-03**: SimplexTree 数据结构（带索引的单纯复形存储）
- [ ] **CORE-04**: BoundaryMatrix 稀疏数据结构（CSR-style，避免 dense O(n²) 爆炸）
- [ ] **CORE-05**: PHEngineRipser 实现（0D/1D 优化，sparse reduction）
- [ ] **CORE-06**: PersistenceDiagram 输出格式（birth-death pairs + dimension）
- [ ] **CORE-07**: Ripser 输出一致性验证测试套件（逐点对比 benchmark）

### Runtime Dispatch

- [ ] **DISP-01**: std::variant + visitor 算法的运行时选择框架
- [ ] **DISP-02**: 决策函数接口（输入问题特征 → 选择最优算法）
- [ ] **DISP-03**: Filtration + HomologyEngine 组合策略
- [ ] **DISP-04**: PHEngineMatrix 实现（精确矩阵约简，高维备用引擎）
- [ ] **DISP-05**: PHEngineMorse 实现（Morse-based homology engine）

### Extended Capabilities

- [ ] **EXT-01**: Cubical filtration 实现（体素数据支持）
- [ ] **EXT-02**: Cech filtration 实现
- [ ] **EXT-03**: Alpha Complex 支持（网格中心 CAx 工作流优化）
- [ ] **EXT-04**: Wasserstein distance 引擎（图比较，ML feature pipeline）
- [ ] **EXT-05**: Bottleneck distance 引擎
- [ ] **EXT-06**: std::jthread 并行化基础设施（cooperative cancellation）

### OCCT Integration

- [ ] **OCCT-01**: BRep → PointCloud 转换 adapter
- [ ] **OCCT-02**: OCCT mesh demo（端到端形状分析示例）
- [ ] **OCCT-03**: OCCT find_package 集成支持

### Domain API

- [ ] **DOM-01**: shape_recognition.hpp（形状识别入口）
- [ ] **DOM-02**: feature_extraction.hpp（特征提取 API）
- [ ] **DOM-03**: mesh_analysis.hpp（网格分析 API）
- [ ] **DOM-04**: 安装/导出支持（install targets）

### Quality

- [ ] **QUAL-01**: 单元测试覆盖核心算法正确性
- [ ] **QUAL-02**: 内存泄漏检测（asan/msan）
- [ ] **QUAL-03**: ABI 稳定性验证（符号导出 + 不同编译标志下的一致性）

## v2 Requirements

### Advanced Homology

- [ ] **V2-01**: 高维 PH（2D+）正确性保证
- [ ] **V2-02**: 其他素数域支持（非 F2）
- [ ] **V2-03**: Morse-Smale 复形支持

### Performance

- [ ] **V2-04**: 大规模网格流式处理（out-of-core）
- [ ] **V2-05**: GPU 加速（CUDA/ROCm可选）
- [ ] **V2-06**: TBB task-based 并行（如 std::jthread 不足）

### Integration

- [ ] **V2-07**: 其他 CAx 内核 adapter（SolidWorks, Siemens NX, FreeCAD）
- [ ] **V2-08**: Python bindings（pybind11）
- [ ] **V2-09**: WebAssembly 导出

## Out of Scope

| Feature | Reason |
|---------|--------|
| 独立可视化工具 | 集成方负责渲染，本库专注计算 |
| 分布式计算 | 单机优化优先 |
| 非欧几里得空间支持 | 聚焦 L2 度量 |
| 独立 I/O 格式 | 标准化格式（DIPHA binary）可选，专注计算 |
| GUI/调试工具 | 面向库用户，非最终用户 |

## Traceability

| Requirement | Phase | Status |
|-------------|-------|--------|
| FOUND-01 | Phase 1 | Pending |
| FOUND-02 | Phase 1 | Pending |
| FOUND-03 | Phase 1 | Pending |
| FOUND-04 | Phase 1 | Pending |
| FOUND-05 | Phase 1 | Pending |
| FOUND-06 | Phase 1 | Pending |
| FOUND-07 | Phase 1 | Pending |
| CORE-01 | Phase 2 | Pending |
| CORE-02 | Phase 2 | Pending |
| CORE-03 | Phase 2 | Pending |
| CORE-04 | Phase 2 | Pending |
| CORE-05 | Phase 2 | Pending |
| CORE-06 | Phase 2 | Pending |
| CORE-07 | Phase 2 | Pending |
| DISP-01 | Phase 3 | Pending |
| DISP-02 | Phase 3 | Pending |
| DISP-03 | Phase 3 | Pending |
| DISP-04 | Phase 4 | Pending |
| DISP-05 | Phase 4 | Pending |
| EXT-01 | Phase 4 | Pending |
| EXT-02 | Phase 4 | Pending |
| EXT-03 | Phase 4 | Pending |
| EXT-04 | Phase 4 | Pending |
| EXT-05 | Phase 4 | Pending |
| EXT-06 | Phase 4 | Pending |
| OCCT-01 | Phase 3 | Pending |
| OCCT-02 | Phase 3 | Pending |
| OCCT-03 | Phase 1 | Pending |
| DOM-01 | Phase 5 | Pending |
| DOM-02 | Phase 5 | Pending |
| DOM-03 | Phase 5 | Pending |
| DOM-04 | Phase 5 | Pending |
| QUAL-01 | Phase 2 | Pending |
| QUAL-02 | Phase 2 | Pending |
| QUAL-03 | Phase 1 | Pending |

**Coverage:**
- v1 requirements: 34 total
- Mapped to phases: 34
- Unmapped: 0 ✓

---
*Requirements defined: 2026-04-12*
*Last updated: 2026-04-12 after research synthesis*
