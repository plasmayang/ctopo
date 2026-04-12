#pragma once
/**
 * ctopo — C++20 Header-Only TDA Library
 * Version: 1.0.0
 * MIT License
 *
 * Master include header. Users can #include "ctopo/ctopo.hpp" to get
 * all public types, concepts, handles, and memory infrastructure.
 */

// Core types and concepts (no external dependencies)
#include "ctopo/types.hpp"
#include "ctopo/concepts.hpp"
#include "ctopo/handles.hpp"
#include "ctopo/memory.hpp"

// Implementation helpers
#include "ctopo/detail/pimpl.hpp"

namespace ctopo {
    inline namespace v1 {
        // All public API symbols live here
        // ctopo::X is synonymous with ctopo::v1::X
    }
}

#endif // CTEOPO_CTOPO_HPP
