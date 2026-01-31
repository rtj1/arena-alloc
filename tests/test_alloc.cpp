/**
 * @file test_alloc.cpp
 * @brief Tests for arena and slab allocators
 */

#include "../include/arena_alloc.hpp"
#include <iostream>
#include <chrono>
#include <vector>
#include <list>
#include <cassert>

using namespace alloc;

// Test struct
struct Node {
    int value;
    Node* next;
    char padding[56];  // 64 bytes total

    Node() : value(0), next(nullptr) {}
    Node(int v, Node* n) : value(v), next(n) {}
};

void test_arena_basic() {
    std::cout << "Testing Arena basic operations..." << std::endl;

    Arena arena(4096);

    // Allocate various types
    int* i = arena.alloc<int>(42);
    assert(*i == 42);

    double* d = arena.alloc<double>(3.14);
    assert(*d == 3.14);

    // Allocate array
    int* arr = arena.alloc_array<int>(10);
    for (int j = 0; j < 10; ++j) {
        arr[j] = j;
    }
    assert(arr[5] == 5);

    std::cout << "  Used: " << arena.used() << " bytes" << std::endl;
    std::cout << "  PASSED" << std::endl;
}

void test_arena_reset() {
    std::cout << "Testing Arena reset..." << std::endl;

    Arena arena(1024);

    // Allocate some memory
    arena.alloc<int>(1);
    arena.alloc<int>(2);
    arena.alloc<int>(3);

    size_t used_before = arena.used();
    assert(used_before > 0);

    // Reset
    arena.reset();
    assert(arena.used() == 0);

    // Can allocate again
    int* i = arena.alloc<int>(99);
    assert(*i == 99);

    std::cout << "  PASSED" << std::endl;
}

void test_slab_basic() {
    std::cout << "Testing Slab basic operations..." << std::endl;

    Slab<Node> slab;

    // Allocate nodes
    Node* n1 = slab.construct(1, nullptr);
    Node* n2 = slab.construct(2, n1);
    Node* n3 = slab.construct(3, n2);

    assert(n1->value == 1);
    assert(n2->value == 2);
    assert(n3->next == n2);

    assert(slab.allocated_count() == 3);

    // Free one
    slab.destroy(n2);
    assert(slab.allocated_count() == 2);

    // Allocate again (should reuse freed slot)
    Node* n4 = slab.construct(4, nullptr);
    assert(slab.allocated_count() == 3);

    slab.destroy(n1);
    slab.destroy(n3);
    slab.destroy(n4);

    assert(slab.allocated_count() == 0);

    std::cout << "  PASSED" << std::endl;
}

void test_pool_basic() {
    std::cout << "Testing Pool basic operations..." << std::endl;

    Pool<4096> pool;

    // Allocate various sizes
    void* p8 = pool.allocate(8);
    void* p64 = pool.allocate(64);
    void* p256 = pool.allocate(256);
    void* p1024 = pool.allocate(1024);

    assert(p8 != nullptr);
    assert(p64 != nullptr);
    assert(p256 != nullptr);
    assert(p1024 != nullptr);

    // Deallocate
    pool.deallocate(p8, 8);
    pool.deallocate(p64, 64);
    pool.deallocate(p256, 256);
    pool.deallocate(p1024, 1024);

    // Allocate again
    void* p8_2 = pool.allocate(8);
    assert(p8_2 != nullptr);

    pool.deallocate(p8_2, 8);

    std::cout << "  PASSED" << std::endl;
}

void test_stl_allocator() {
    std::cout << "Testing STL ArenaAllocator..." << std::endl;

    Arena arena(1 << 20);  // 1MB

    // Use with vector
    std::vector<int, ArenaAllocator<int>> vec{ArenaAllocator<int>(arena)};
    for (int i = 0; i < 1000; ++i) {
        vec.push_back(i);
    }
    assert(vec.size() == 1000);
    assert(vec[500] == 500);

    std::cout << "  PASSED" << std::endl;
}

void benchmark_arena() {
    std::cout << "\nBenchmarking Arena vs malloc..." << std::endl;

    const int iterations = 1000000;

    // Benchmark malloc
    {
        auto start = std::chrono::high_resolution_clock::now();
        for (int i = 0; i < iterations; ++i) {
            void* p = malloc(64);
            free(p);
        }
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start);
        std::cout << "  malloc/free: " << duration.count() / iterations << " ns/op" << std::endl;
    }

    // Benchmark arena
    {
        Arena arena(iterations * 64);

        auto start = std::chrono::high_resolution_clock::now();
        for (int i = 0; i < iterations; ++i) {
            arena.alloc(64);
        }
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start);
        std::cout << "  Arena alloc: " << duration.count() / iterations << " ns/op" << std::endl;
    }
}

void benchmark_slab() {
    std::cout << "\nBenchmarking Slab vs new/delete..." << std::endl;

    const int iterations = 1000000;

    // Benchmark new/delete
    {
        auto start = std::chrono::high_resolution_clock::now();
        for (int i = 0; i < iterations; ++i) {
            Node* p = new Node;
            delete p;
        }
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start);
        std::cout << "  new/delete: " << duration.count() / iterations << " ns/op" << std::endl;
    }

    // Benchmark slab
    {
        Slab<Node, 1024> slab(1000);  // Pre-allocate

        auto start = std::chrono::high_resolution_clock::now();
        for (int i = 0; i < iterations; ++i) {
            void* p = slab.allocate();
            slab.deallocate(p);
        }
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start);
        std::cout << "  Slab alloc/free: " << duration.count() / iterations << " ns/op" << std::endl;
    }
}

int main() {
    std::cout << "Arena/Slab Allocator Tests" << std::endl;
    std::cout << "==========================" << std::endl;

    try {
        test_arena_basic();
        test_arena_reset();
        test_slab_basic();
        test_pool_basic();
        test_stl_allocator();

        benchmark_arena();
        benchmark_slab();

        std::cout << "\nAll tests passed!" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
