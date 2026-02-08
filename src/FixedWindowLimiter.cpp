#include "FixedWindowLimiter.h"

FixedWindowLimiter::FixedWindowLimiter(size_t maxRequests, std::chrono::milliseconds windowMs, std::shared_ptr<IClock> clock)
    : IRateLimiter(clock), window_ms_(windowMs), max_requests_(maxRequests), window_start_(clock_->now()), counter_(0) {}

bool FixedWindowLimiter::allow()
{
    std::lock_guard<std::mutex> lg(m_);
    auto now = clock_->now();
    if (now - window_start_ >= window_ms_)
    {
        window_start_ = now;
        counter_ = 0;
    }
    if (counter_ < max_requests_)
    {
        ++counter_;
        return true;
    }
    return false;
}