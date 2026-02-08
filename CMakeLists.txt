cmake_minimum_required(VERSION 3.15)
project(rate_limiter VERSION 1.0 LANGUAGES CXX)

# === Options ===
option(BUILD_TESTS "Build unit tests" ON)

# === C++ standard ===
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# === Compiler warnings (cross-platform) ===
if (MSVC)
    add_compile_options(/W4 /WX-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
endif()

# === Source layout ===
set(PROJECT_INCLUDE_DIR "${PROJECT_SOURCE_DIR}/include")
set(PROJECT_SRC_DIR     "${PROJECT_SOURCE_DIR}/src")
set(PROJECT_TEST_DIR    "${PROJECT_SOURCE_DIR}/tests")

# === Library sources (core) ===
set(RL_SOURCES
    ${PROJECT_SRC_DIR}/FixedWindowLimiter.cpp
    ${PROJECT_SRC_DIR}/TokenBucketLimiter.cpp
    ${PROJECT_SRC_DIR}/SlidingWindowCounter.cpp
    ${PROJECT_SRC_DIR}/RateLimiterManager.cpp
    # Add other .cpp implementation files here if you create them
)

# verify files exist (optional helpful message)
foreach(f ${RL_SOURCES})
    if (NOT EXISTS ${f})
        message(WARNING "Expected source file not found: ${f}")
    endif()
endforeach()

# === Create library ===
add_library(rate_limiter_lib STATIC ${RL_SOURCES})

# Make headers available to consumers
target_include_directories(rate_limiter_lib
    PUBLIC
        $<BUILD_INTERFACE:${PROJECT_INCLUDE_DIR}>
        $<INSTALL_INTERFACE:include>
)

# Link threads portably (used by mutex/pthread)
find_package(Threads REQUIRED)
target_link_libraries(rate_limiter_lib PUBLIC Threads::Threads)

# === Demo executable ===
set(DEMO_SRC ${PROJECT_SRC_DIR}/main.cpp)
if (EXISTS ${DEMO_SRC})
    add_executable(rate_limiter_demo ${DEMO_SRC})
    target_include_directories(rate_limiter_demo PRIVATE ${PROJECT_INCLUDE_DIR})
    target_link_libraries(rate_limiter_demo PRIVATE rate_limiter_lib)
else()
    message(STATUS "No demo main.cpp found at ${DEMO_SRC}; skipping demo target.")
endif()

# === Tests executable (optional) ===
if (BUILD_TESTS)
    set(TEST_SRC ${PROJECT_TEST_DIR}/test_rate_limiter.cpp)
    if (EXISTS ${TEST_SRC})
        add_executable(rate_limiter_tests ${TEST_SRC})
        target_include_directories(rate_limiter_tests PRIVATE ${PROJECT_INCLUDE_DIR})
        target_link_libraries(rate_limiter_tests PRIVATE rate_limiter_lib)
        # Optionally add a convenient alias to run tests with "ctest"
        enable_testing()
        add_test(NAME rate_limiter_tests COMMAND rate_limiter_tests)
    else()
        message(STATUS "No test file found at ${TEST_SRC}; skipping test target.")
    endif()
endif()

# === Installation (optional) ===
install(TARGETS rate_limiter_lib
        ARCHIVE DESTINATION lib
        LIBRARY DESTINATION lib
        RUNTIME DESTINATION bin)

install(DIRECTORY ${PROJECT_INCLUDE_DIR}/
        DESTINATION include
        FILES_MATCHING PATTERN "*.h")

# === Convenience targets ===
if (TARGET rate_limiter_demo)
    add_custom_target(run_demo
        DEPENDS rate_limiter_demo
        COMMAND rate_limiter_demo
        WORKING_DIRECTORY ${CMAKE_PROJECT_DIR}
        COMMENT "Build and run demo"
    )
endif()