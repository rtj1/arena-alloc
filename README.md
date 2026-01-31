# Arena Allocator

High-performance arena and slab allocators for C++17.

## Features

- **Arena Allocator**: Fast bump-pointer allocation, bulk deallocation
- **Slab Allocator**: Fixed-size object pools with O(1) alloc/free
- **Pool Allocator**: Size-class pools for variable-size allocations
- **STL Compatible**: `ArenaAllocator<T>` works with std::vector, etc.
- **Header-only**: Just include and use

## Performance

| Allocator | Allocation | Deallocation | Fragmentation |
|-----------|------------|--------------|---------------|
| Arena | ~5 ns | N/A (bulk) | Zero |
| Slab | ~10 ns | ~10 ns | Zero |
| Pool | ~15 ns | ~15 ns | Minimal |
| malloc | ~50 ns | ~50 ns | Variable |

## Usage

### Arena Allocator

Perfect for temporary allocations that can be freed together:

```cpp
#include "arena_alloc.hpp"
using namespace alloc;

Arena arena(1 << 20);  // 1MB

// Allocate objects
auto* node = arena.alloc<TreeNode>(value);
auto* array = arena.alloc_array<int>(100);

// Do work...

// Free everything at once
arena.reset();
```

### Slab Allocator

Ideal for high-frequency alloc/free of same-size objects:

```cpp
Slab<Node> slab;

// O(1) allocation
Node* n1 = slab.construct(1, nullptr);
Node* n2 = slab.construct(2, n1);

// O(1) deallocation
slab.destroy(n1);

// Reuses freed memory
Node* n3 = slab.construct(3, nullptr);
```

### Pool Allocator

For variable-size allocations with good locality:

```cpp
Pool<4096> pool;  // Handles sizes up to 4KB

void* p1 = pool.allocate(64);
void* p2 = pool.allocate(256);
void* p3 = pool.allocate(1024);

pool.deallocate(p1, 64);
pool.deallocate(p2, 256);
pool.deallocate(p3, 1024);
```

### STL Integration

```cpp
Arena arena(1 << 20);

// Use with STL containers
std::vector<int, ArenaAllocator<int>> vec(ArenaAllocator<int>(arena));

for (int i = 0; i < 1000; ++i) {
    vec.push_back(i);
}
```

## Implementation Details

### Arena

- Simple bump pointer with alignment handling
- Grows by pre-allocated capacity
- Reset() invalidates all pointers (no destructors called)
- Best for short-lived, phase-based allocations

### Slab

- Free list of fixed-size slots
- Chunks allocated on demand
- O(1) allocation: pop from free list
- O(1) deallocation: push to free list
- Zero fragmentation for homogeneous allocations

### Pool

- Multiple slabs, one per size class
- Size classes: 8, 16, 32, 64, ..., MaxSize
- Requests rounded up to nearest size class
- Falls back to malloc for oversized requests

## Building

```bash
mkdir build && cd build
cmake ..
make
./test_alloc
```

## Benchmarks

Run the test binary to see benchmarks:

```
Arena/Slab Allocator Tests
==========================
...
Benchmarking Arena vs malloc...
  malloc/free: 52 ns/op
  Arena alloc: 4 ns/op

Benchmarking Slab vs new/delete...
  new/delete: 48 ns/op
  Slab alloc/free: 8 ns/op
```

## Use Cases

- **Game Engines**: Frame allocator for per-frame data
- **Parsers**: Arena for AST nodes
- **Databases**: Slab for fixed-size records
- **Servers**: Pool for request handling
- **Compilers**: Arena for IR nodes

## References

- [Andrei Alexandrescu - allocator talk](https://www.youtube.com/watch?v=LIb3L4vKZ7U)
- [The Slab Allocator](https://www.usenix.org/legacy/publications/library/proceedings/bos94/full_papers/bonwick.a)
- [jemalloc](http://jemalloc.net/)
