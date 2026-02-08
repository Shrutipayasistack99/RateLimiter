#pragma once
#include "RateLimiter.h"
#include <mutex>

class TokenBucketLimiter : public IRateLimiter
{
public:
    // capacity: max tokens
    // refill_per_sec: tokens added per second
    TokenBucketLimiter(double capacity, double refill_per_sec, std::shared_ptr<IClock> clock = std::make_shared<SystemClock>());
    bool allow() override;

private:
    const double capacity_;
    const double refill_per_sec_;
    double tokens_;
    std::chrono::steady_clock::time_point last_refill_;
    std::mutex m_;
};