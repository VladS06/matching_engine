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