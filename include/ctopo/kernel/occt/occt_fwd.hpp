#pragma once
#ifdef CTOPO_HAS_OCCT
#include <TopoDS_Shape.hxx>
#endif

namespace ctopo::v1::kernel::occt {

#ifdef CTOPO_HAS_OCCT
    using OCCT_Shape = TopoDS_Shape;
#else
    // Stub type when OCCT not available — never dereferenced
    struct OCCT_Shape {
        void* opaque_ = nullptr;
    };
#endif

} // namespace ctopo::v1::kernel::occt
