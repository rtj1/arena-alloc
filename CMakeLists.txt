cmake_minimum_required(VERSION 3.14)
project(arena_alloc LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Header-only library
add_library(arena_alloc INTERFACE)
target_include_directories(arena_alloc INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

# Tests
enable_testing()
add_executable(test_alloc tests/test_alloc.cpp)
target_link_libraries(test_alloc PRIVATE arena_alloc)
target_compile_options(test_alloc PRIVATE -O3)

add_test(NAME test_alloc COMMAND test_alloc)

# Install
install(DIRECTORY include/ DESTINATION include)
install(TARGETS arena_alloc EXPORT arena_allocTargets)
install(EXPORT arena_allocTargets
    FILE arena_allocConfig.cmake
    NAMESPACE alloc::
    DESTINATION lib/cmake/arena_alloc
)
