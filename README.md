# C++ Rate Limiter

A modular and extensible **Rate Limiter library in C++** demonstrating multiple rate limiting algorithms with thread-safe design.

## Features
- Multiple algorithms supported  
  - Fixed Window  
  - Token Bucket  
  - Sliding Window Counter  
- Per-key rate limiting
- Thread-safe implementation
- Factory-based extensible design
- CMake build system
- Unit tests included

## Project Structure
rate-limiter/
├── CMakeLists.txt
├── include/ # Header files
├── src/ # Implementation files
├── tests/ # Unit tests
└── README.md


## Build Instructions

```bash
mkdir build && cd build
cmake ..
make
```

# Run demo
```bash
./rate_limiter_demo
```
# Run tests
```bash
./rate_limiter_tests
```
