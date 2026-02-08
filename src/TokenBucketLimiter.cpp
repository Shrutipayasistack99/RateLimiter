#include "TokenBucketLimiter.h"
#include <algorithm>

TokenBucketLimiter::TokenBucketLimiter(double capacity, double refill_per_sec, std::shared_ptr<IClock> clock)
    : IRateLimiter(clock), capacity_(capacity), refill_per_sec_(refill_per_sec), tokens_(capacity), last_refill_(clock_->now()) {}

bool TokenBucketLimiter::allow()
{
    std::lock_guard<std::mutex> lg(m_);
    auto now = clock_->now();
    using namespace std::chrono;
    double elapsed_s = duration_cast<duration<double>>(now - last_refill_).count();
    if (elapsed_s > 0)
    {
        tokens_ = std::min(capacity_, tokens_ + elapsed_s * refill_per_sec_);
        last_refill_ = now;
    }
    if (tokens_ >= 1.0)
    {
        tokens_ -= 1.0;
        return true;
    }
    return false;
}