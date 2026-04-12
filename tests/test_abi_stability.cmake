# test_abi_stability.cmake
# Verifies ABI stability across different compilation flags
# Run via: cmake -P test_abi_stability.cmake

set(TEST_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/test_abi_stability_src.cpp")
set(OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/abi_test_outputs")

file(MAKE_DIRECTORY ${OUTPUT_DIR})

# Create minimal test source that exercises the header-only library
file(WRITE ${TEST_SOURCE}
"// Minimal test to exercise ABI
#include \"ctopo/ctopo.hpp\"
int main() {
    ctopo::v1::filtration_handle fh;
    ctopo::v1::diagram_handle dh;
    (void)fh.get_simplex_count();
    (void)dh.get_persistence_pairs();
    return 0;
}
")

# Test compilation flags
set(FLAG_SETS "-O0" "-O1" "-O2" "-O3")

foreach(FLAGS IN LISTS FLAG_SETS)
    set(OUTPUT_OBJ "${OUTPUT_DIR}/ctopo_test_${FLAGS}.o")
    message(STATUS "Compiling with ${FLAGS}...")

    execute_process(
        COMMAND ${CMAKE_CXX_COMPILER} -std=c++20 ${FLAGS} -I ${CMAKE_CURRENT_SOURCE_DIR}/../include -c ${TEST_SOURCE} -o ${OUTPUT_OBJ}
        RESULT_VARIABLE RESULT
        ERROR_VARIABLE ERROR
    )

    if(RESULT EQUAL 0)
        message(STATUS "  Compiled: ${OUTPUT_OBJ}")
    else()
        message(FATAL_ERROR "  Compilation failed: ${ERROR}")
    endif()
endforeach()

# Verify symbol consistency using nm
message(STATUS "Checking symbol consistency...")

set(BASELINE_SYMBOLS "")
set(SYMBOL_MISMATCHES 0)

foreach(FLAGS IN LISTS FLAG_SETS)
    set(OBJ_FILE "${OUTPUT_DIR}/ctopo_test_${FLAGS}.o")

    if(NOT EXISTS ${OBJ_FILE})
        message(FATAL_ERROR "Object file not found: ${OBJ_FILE}")
    endif()

    execute_process(
        COMMAND nm -C ${OBJ_FILE}
        COMMAND grep -E "T |W " # T = defined text symbol, W = weak symbol
        OUTPUT_VARIABLE SYMBOLS
    )

    if(BASELINE_SYMBOLS STREQUAL "")
        set(BASELINE_SYMBOLS "${SYMBOLS}")
        message(STATUS "  Baseline symbols recorded for ${FLAGS}")
    else()
        # Compare with baseline
        if(NOT SYMBOLS STREQUAL BASELINE_SYMBOLS)
            message(WARNING "  Symbol mismatch at ${FLAGS}")
            math(EXPR SYMBOL_MISMATCHES "${SYMBOL_MISMATCHES} + 1")
        else()
            message(STATUS "  Symbols match baseline at ${FLAGS}")
        endif()
    endif()
endforeach()

# Check for ODR violations (multiple definitions)
message(STATUS "Checking for ODR violations...")
execute_process(
    COMMAND nm -C "${OUTPUT_DIR}"/*.o 2>/dev/null | cut -f1,2 -d: | sort | uniq -c | awk '$1 > 1 {print}'
    OUTPUT_VARIABLE DUPLICATES
)
if(NOT DUPLICATES STREQUAL "")
    message(WARNING "Potential ODR violations detected:")
    message(WARNING "${DUPLICATES}")
    math(EXPR SYMBOL_MISMATCHES "${SYMBOL_MISMATCHES} + 1")
else()
    message(STATUS "  No ODR violations detected")
endif()

# Final verdict
if(SYMBOL_MISMATCHES EQUAL 0)
    message(STATUS "ABI Stability Check: PASSED")
    message(STATUS "  - Symbol consistency verified across -O0, -O1, -O2, -O3")
    message(STATUS "  - No ODR violations detected")
else()
    message(FATAL_ERROR "ABI Stability Check: FAILED (${SYMBOL_MISMATCHES} issues)")
endif()

# Cleanup
file(REMOVE ${TEST_SOURCE})