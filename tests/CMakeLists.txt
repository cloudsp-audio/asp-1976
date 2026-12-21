# Device tests for the 1976 model. Built when ASP_BUILD_TESTS is ON; they reuse the framework's
# test helpers (framework/tests/common and framework/tests/signals).
asp_find_catch2()

set(ASP_FRAMEWORK_TESTS_DIR "${ANALOG_FRAMEWORK_DIR}/tests")

# The allocation counter replaces global operator new, so its objects go into each test program.
add_library(asp_device_test_harness OBJECT
    "${ASP_FRAMEWORK_TESTS_DIR}/common/DeviceHarness.cpp"
    "${ASP_FRAMEWORK_TESTS_DIR}/common/AllocationCounter.cpp")
target_include_directories(asp_device_test_harness PUBLIC "${ASP_FRAMEWORK_TESTS_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(asp_device_test_harness PUBLIC analog::core analog::shared_dsp Catch2::Catch2)

function(asp_add_device_test name source)
    add_executable(${name} devices/1976/${source})
    target_link_libraries(${name} PRIVATE asp_device_test_harness Catch2::Catch2WithMain)
    if(MSVC)
        target_compile_options(${name} PRIVATE /W4 /permissive- /utf-8)
    else()
        target_compile_options(${name} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME ${name} COMMAND ${name} ${ARGN})
endfunction()

asp_add_device_test(asp_1976_linear limiter_linear_test.cpp)
asp_add_device_test(asp_1976_loop limiter_loop_test.cpp)
asp_add_device_test(asp_1976_robustness limiter_robustness_test.cpp)
