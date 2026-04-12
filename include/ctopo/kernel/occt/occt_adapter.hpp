#pragma once
#include "ctopo/kernel/occt/occt_fwd.hpp"
#include <vector>

namespace ctopo::v1::kernel::occt {

class occt_adapter {
public:
    // Point cloud representation
    using PointCloud = std::vector<OCCT_Shape>;  // placeholder — uses Point3d from types.hpp

    // Convert BRep shape to point cloud for TDA analysis
    // Returns empty PointCloud if CTOPO_HAS_OCCT not defined
    PointCloud to_point_cloud(const OCCT_Shape& shape) const;

    // Topology metadata extraction
    struct TopologySummary {
        int vertex_count = 0;
        int edge_count = 0;
        int face_count = 0;
        int solid_count = 0;
    };
    TopologySummary topology_summary(const OCCT_Shape& shape) const;
};

// Include implementation after type declarations (Pimpl pattern)
#include "ctopo/kernel/occt/occt_adapter.ipp"

} // namespace ctopo::v1::kernel::occt
