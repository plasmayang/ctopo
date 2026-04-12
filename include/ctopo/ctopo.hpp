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
#include "ctopo/memory.hpp"

// Storage and filtration (depends on handles for handles.hpp)
// Must be before handles.hpp to break circular dependency in handles.ipp
#include "ctopo/storage/simplex_tree.hpp"
#include "ctopo/handles.hpp"

// Implementation helpers
#include "ctopo/detail/pimpl.hpp"

namespace ctopo {
    inline namespace v1 {
        // All public API symbols live here
        // ctopo::X is synonymous with ctopo::v1::X
    }
}
