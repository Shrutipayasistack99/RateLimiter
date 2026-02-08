#pragma once
#include "RateLimiter.h"
#include <vector>
#include <mutex>
#include <chrono>

class SlidingWindowCounter : public IRateLimiter
{
public:
    // windowMs: total window size
    // bucketCount: number of buckets to split the window into
    SlidingWindowCounter(size_t maxRequests, std::chrono::milliseconds windowMs, size_t bucketCount = 10,
                         std::shared_ptr<IClock> clock = std::make_shared<SystemClock>());
    bool allow() override;

private:
    std::vector<size_t> buckets_;
    size_t bucket_count_;
    std::chrono::milliseconds bucket_duration_;
    size_t max_requests_;
    size_t current_index_;s
    std::chrono::steady_clock::time_point last_tick_;
    std::mutex m_;

    void rotateIfNeeded(const std::chrono::steady_clock::time_point &now);
};