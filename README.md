# ctopo

基于 C++20，借鉴 SOTA 的 Persistent Homology 计算与 TDA 项目，着眼于支撑下一代 CAx 几何内核产品，打造 Persistent Homology 与 TDA 项目标杆。

## 架构

本项目已经整合了 `math_cc` 的核心代数计算引擎作为底层驱动（位于 `src/engine`）。
- **ctopo**: 提供高级的 TDA 抽象、Concepts、Pimpl Handles（隐藏实现细节以保证 ABI 稳定），以及 `std::pmr` 内存池优化。
- **engine (原 math_cc)**: 提供极致优化的 ECS 拓扑映射体系（DynamicComplex）和稀疏矩阵求解器（StaticComplex），通过 Z2 域高斯消元求解同调群和 Betti 数。

## 编译与测试

使用 CMake 构建：
```bash
cmake -B build
cmake --build build
ctest --test-dir build
```
