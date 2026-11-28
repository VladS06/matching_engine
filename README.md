Zero-Copy Limit Order Matching Engine
A high-frequency, cross-language order matching engine integrating a zero-allocation C11 hardware backend with a Java Spring Boot REST frontend.
Architectural Overview
Built a cross-language order matching engine based on JNI that uses Off-heap memory allocation to avoid Java’s garbage collector compaction. The orders array is allocated directly from the OS, pinning it in physical RAM, guaranteeing the memory address pointer remains valid all throughout the execution of the program.
1. Zero-Allocation Silicon Backend (C11)
   Static Memory Pool: Completely bypasses OS-level malloc and free operations during live trading. Nodes are pre-allocated at startup and recycled deterministically via lock-free pointer arithmetic.
   Cache-Aligned Execution: Limit orders are packed into contiguous 20-byte structs, specifically designed to maximize L1 CPU cache hits and virtually eliminate cache-line misses during order book traversal.
2. Zero-Copy Memory Bridge (JNI)
   Direct Memory Mapping: The JVM reads the C engine's memory state natively using a mapped ByteBuffer.
   Garbage Collection Immunity: By reading raw bytes directly from off-heap physical memory, the engine prevents JVM heap fragmentation and entirely eliminates GC pause times on the execution hot path.
   Repository Structure
   core-c/ — The hardware-level limit order book and CMake build system.
   api-java/ — The Spring Boot web controller and JNI bridge interface.
   build.sh — The automated compiler pipeline.
   Build and Execution
   The build pipeline completely decouples the JVM classpath from the native compiler, allowing instant C compilation without resolving Java dependencies.

## Performance & Latency Benchmarks

Benchmarked on **Apple M4 Pro** (`-O3 -DNDEBUG -mcpu=native -DBENCHMARK`) running the standalone C matching core decoupled from JNI overhead.
* **Order Processing Workload:** 949,952 steady-state orders (following 50,000 warm-up orders) exercising arena allocation, sorted intrusive doubly-linked list insertion, price-time priority matching, and $O(1)$ cancel/free recycling within a 512-order active window. Per-order latency was sampled across 64-order batches (`CLOCK_MONOTONIC`) to eliminate sub-microsecond timer quantization.
* **Snapshot Serialization Workload:** 10,000 full order-book snapshots across 1,000 resting orders (500 bids + 500 asks), comparing zero-copy off-heap binary tape serialization (`write_side_to_buffer`) against dynamic heap-allocated JSON construction (`StringBuilder` + `snprintf`).

| Metric | Result | Notes |
|---|---:|---|
| **Throughput** | **25.89 M orders/sec** | 949,952 orders in `0.0367 s` (zero dynamic heap allocations) |
| **Median Latency (p50)** | **31.2 ns / order** | Intrusive index manipulation + $O(1)$ embedded free-list |
| **Tail Latency (p99)** | **78.1 ns / order** | Steady-state resting depth with ABA-safe `RingEntry` cancellations |
| **Binary Tape Snapshot** | **1,903.5 ns / call** | `20,008` bytes (`~1.90 ns/order`), UB-free `memcpy` off-heap buffer |
| **JSON `StringBuilder` Snapshot** | **83,109.7 ns / call** | `38,412` bytes, dynamic `realloc` + `snprintf` formatting |
| **Serialization Speedup** | **43.7× faster** | **1.92×** smaller payload footprint (`20.0 KB` vs. `38.4 KB`) |

1. Compile the Silicon Backend
# Unlock the build script
chmod +x build.sh

# Generate the CMake release build and compile the shared library
./build.sh

2. Boot the Application Server
   cd api-java/1.0-snapshot
   ./gradlew bootRun

3. API Endpoints
   POST /api/orders/send — Submit a new order.
   GET /api/orders/book — Retrieve the full limit order book via the zero-copy buffer.
   When you read through this architecture document from top to bottom, is there any specific mechanical detail about your custom structs or order insertion logic that you feel needs to be explicitly highlighted for a quantitative reviewer?