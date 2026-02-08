
# Overview

This document describes the software design for the **Rate Limiter** C++ project (single-process, in-memory). It covers functional & non-functional requirements, architecture, component responsibilities, concurrency and locking strategy, algorithms, UML diagrams, testing plan, deployment/CI, monitoring and future extension points.

# Goals & Scope

**Primary goal:** Provide a thread-safe set of pluggable rate-limiting algorithms (Fixed Window, Sliding Window Counter, Token Bucket), plus a `RateLimiterManager` that provides per-key (per-client) limits.

**In-scope:**

* In-memory, single-process rate-limiting implementations
* Deterministic unit tests via mockable clock abstraction
* Pluggable factory for creating limiter types per key
* C++17 codebase with CMake build

**Out-of-scope (but considered):**

* Persistent or distributed store (Redis adapter is an extension)
* Global, cross-process coordination (requires external store / consensus)
* High-performance lock-free sharded counters (future work)

# Requirements

## Functional

* Provide `IRateLimiter` interface with `bool allow()` semantics.
* Implement:

  * Fixed Window limiter
  * Sliding Window Counter limiter
  * Token Bucket limiter
* Expose `RateLimiterManager` to map key -> limiter and `allow(key)` method.
* Allow runtime selection of limiter type via factory callback.

## Non-functional

* Thread-safe for concurrent allow() calls.
* Deterministic unit tests (mock clock).
* C++17, no external dependencies (except optional build/test libs).
* Easy to extend with new limiter types.

# High-level architecture

* `include/` — public headers: `RateLimiter.h`, limiter headers, `RateLimiterManager.h`, `Clock.h`, `RateLimiterFactory.h`.
* `src/` — implementation .cpp files for limiters + manager + demo.
* `tests/` — unit tests using `MockClock` and assertions (or Catch2 / GoogleTest if opted).
* `CMakeLists.txt` — build configuration.


# Design Principles & Patterns

* **Strategy** — `RateLimiter` + concrete limiters.
* **Factory** — `RateLimiterFactory` / `manager.setFactory()` to choose limiter per key.
* **Dependency Injection** — clock injected for determinism.
* **Single Responsibility & Separation of Concerns** — each limiter handles its state + concurrency.
* **Prefer composition over inheritance** where appropriate.

# Component Design

## IClock (Clock.h)

Responsibility: provide `time_point now()` to dependency inject a mockable time source.

## IRateLimiter (RateLimiter.h)

Interface: `virtual bool allow() = 0;` plus destructor. Stores `shared_ptr<IClock>`.

## FixedWindowLimiter

State:

* `window_ms_` (duration), `max_requests_` (size_t)
* `window_start_` (time_point), `counter_` (size_t)
* `std::mutex m_` protecting state

Algorithm:

* On `allow()` lock, check `now - window_start_ >= window_ms_` => reset window.
* If `counter_ < max_requests_` then increment and return true, else false.

Complexity: O(1) per request.

## SlidingWindowCounter

State:

* `buckets_` array, `bucket_count_`, `bucket_duration_`, `max_requests_`
* `current_index_`, `last_tick_`, `std::mutex m_`

Algorithm:

* Rotate buckets by elapsed buckets since `last_tick_`, zero out rolled-over buckets.
* Sum buckets to compute total in window; if below limit allow and increment current bucket.

Complexity: O(B) to sum buckets each allow (B = bucket_count). Can be optimized with running sum.

## TokenBucketLimiter

State:

* `capacity_`, `refill_per_sec_`, `tokens_`, `last_refill_`, `std::mutex m_`

Algorithm:

* Compute elapsed seconds, refill tokens = min(capacity, tokens + elapsed * refill_rate)
* If tokens >= 1 consume one token and allow

Complexity: O(1) per request.

## RateLimiterManager

State:

* `unordered_map<string, shared_ptr<IRateLimiter>> map_`
* `shared_mutex m_` (or `mutex` for C++14 compatibility)
* `FactoryFn factory_` (function to create limiter per key)

Responsibilities:

* `allow(key)` -> `getOrCreate(key)` -> call limiter->allow()
* Lazy create limiters using factory.
* Optional: provide `remove(key)`, `clear()`, `evict()` (TTL / LRU).

Concurrency:

* Read path: try `shared_lock` to find existing limiter.
* If absent: `unique_lock` to create and insert limiter.

# UML Diagrams

## Class diagram

```mermaid
classDiagram
    class IClock {
        <<interface>>
        +time_point now()
    }
    class SystemClock
    class MockClock

    IClock <|-- SystemClock
    IClock <|-- MockClock

    class IRateLimiter {
        <<interface>>
        +bool allow()
        +~IRateLimiter()
    }

    class FixedWindowLimiter {
        -std::chrono::milliseconds window_ms_
        -size_t max_requests_
        -time_point window_start_
        -size_t counter_
        -std::mutex m_
        +bool allow()
    }
    class SlidingWindowCounter {
        -std::vector<size_t> buckets_
        -size_t bucket_count_
        -std::chrono::milliseconds bucket_duration_
        -size_t max_requests_
        -size_t current_index_
        -time_point last_tick_
        -std::mutex m_
        +bool allow()
    }
    class TokenBucketLimiter {
        -double capacity_
        -double tokens_
        -double refill_per_sec_
        -time_point last_refill_
        -std::mutex m_
        +bool allow()
    }

    IRateLimiter <|-- FixedWindowLimiter
    IRateLimiter <|-- SlidingWindowCounter
    IRateLimiter <|-- TokenBucketLimiter

    class RateLimiterManager {
        -std::unordered_map<std::string, std::shared_ptr<IRateLimiter>> map_
        -std::shared_mutex m_
        -FactoryFn factory_
        +void setFactory(FactoryFn)
        +bool allow(const std::string &key)
        -LimiterPtr getOrCreate(const std::string &key)
    }
    RateLimiterManager --> IRateLimiter : holds
```

## Sequence Diagram — Single Request Flow

```mermaid
sequenceDiagram
    participant Client
    participant Manager
    participant Limiter
    Client->>Manager: allow(key)
    Manager->>Manager: shared_lock find key
    alt found
        Manager->>Limiter: allow()
        Limiter-->>Manager: true/false
    else not found
        Manager->>Manager: upgrade to unique_lock
        Manager->>Manager: create limiter via factory
        Manager->>Limiter: allow()
        Limiter-->>Manager: true/false
    end
    Manager-->>Client: true/false
```

## Sequence Diagram — Token Refill (TokenBucketLimiter)

```mermaid
sequenceDiagram
    participant Caller
    participant TokenBucket
    Caller->>TokenBucket: allow()
    TokenBucket->>TokenBucket: now = clock->now()
    TokenBucket->>TokenBucket: refill = elapsed * refill_per_sec
    TokenBucket->>TokenBucket: tokens = min(capacity, tokens + refill)
    alt tokens >= 1
        TokenBucket->>TokenBucket: tokens -= 1
        TokenBucket-->>Caller: true
    else
        TokenBucket-->>Caller: false
    end
```

## State Diagram — TokenBucketLimiter (simplified)

```mermaid
stateDiagram
    [*] --> Idle
    Idle --> Refill : on allow() compute refill
    Refill --> Allowed : tokens >= 1
    Refill --> Rejected : tokens < 1
    Allowed --> Idle
    Rejected --> Idle
```

# Data Structures & Complexity

* `unordered_map<string, shared_ptr<IRateLimiter>>` for per-key storage: O(1) average lookup.
* FixedWindow: O(1) per `allow()`.
* TokenBucket: O(1) per `allow()` arithmetic.
* SlidingWindow: O(B) per `allow()` for naive summation; optimize by maintaining `running_sum` to O(1).

Memory:

* Each limiter holds small state; per-key memory ≈ limiter overhead + algorithm arrays. For very large key counts, use eviction.

# Concurrency & Locking Strategy

Per-limiter locks:

* Each limiter uses its own `std::mutex` protecting the limiter's state only. This reduces contention across keys.

Manager-level locks:

* Use `std::shared_mutex` to allow concurrent reads (finding existing limiter) and serialized creation (unique lock).
* If `std::shared_mutex` not available (older toolchains), use `std::mutex` with single lock for simplicity (lower throughput).

Optimizations:

* Sharded map: partition keyspace into N shards (each with its own mutex) to reduce contention on high cardinality workloads.
* Lock-free reads if limiter pointers are immutable after creation (but creation still needs synchronization). Use `std::atomic_shared_ptr` style or double-check locking (careful).


# Configuration

Configurable parameters (via config file or programmatic API):

* Default limiter type and parameters (per-key default)
* Factory to choose limiter based on key or metadata
* Eviction policy / TTL
* Metrics collection toggles

# API (Public)

C++ public API sketch:

```cpp
// create manager and set factory
RateLimiterManager manager;
manager.setFactory([](const std::string &key) -> RateLimiterManager::LimiterPtr {
    if (key.find("vip:") == 0) return std::make_shared<TokenBucketLimiter>(20, 5.0);
    return std::make_shared<FixedWindowLimiter>(10, std::chrono::milliseconds(1000));
});

// per request
if (manager.allow("user:123")) {
    // process
} else {
    // reject
}
```

# Build

```bash
mkdir build && cd build
cmake ..
make
```

# Run demo
./rate_limiter_demo

# Run tests
./rate_limiter_tests

