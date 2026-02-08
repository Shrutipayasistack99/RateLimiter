#pragma once
#include "RateLimiter.h"
#include <mutex>
#include <chrono>

class FixedWindowLimiter : public IRateLimiter
{
public:
    FixedWindowLimiter(size_t maxRequests, std::chrono::milliseconds windowMs,
                       std::shared_ptr<IClock> clock = std::make_shared<SystemClock>());
    bool allow() override;

private:
    const std::chrono::milliseconds window_ms_;
    const size_t max_requests_;
    std::chrono::steady_clock::time_point window_start_;
    size_t counter_;
    std::mutex m_;
};