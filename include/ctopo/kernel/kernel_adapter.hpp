#pragma once
#include "ctopo/kernel/occt/occt_fwd.hpp"
#include "ctopo/kernel/occt/occt_adapter.hpp"
#include <vector>

namespace ctopo::v1::kernel {

// KernelAdapter concept — abstraction for geometry kernel providers
// Phase 1 provides OCCT adapter; future phases may add other kernels
template<typename T>
concept KernelAdapterConcept = requires(T t, const occt::OCCT_Shape& shape) {
    { t.to_point_cloud(shape) } -> std::same_as<typename occt::occt_adapter::PointCloud>;
    { t.topology_summary(shape) } -> std::same_as<typename occt::occt_adapter::TopologySummary>;
};

} // namespace ctopo::v1::kernel
