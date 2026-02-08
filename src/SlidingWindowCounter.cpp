#include "SlidingWindowCounter.h"
#include <numeric>

SlidingWindowCounter::SlidingWindowCounter(size_t maxRequests, std::chrono::milliseconds windowMs, size_t bucketCount, std::shared_ptr<IClock> clock)
    : IRateLimiter(clock), bucket_count_(bucketCount), bucket_duration_(windowMs / bucketCount), max_requests_(maxRequests), current_index_(0), last_tick_(clock_->now())
{
    buckets_.assign(bucket_count_, 0);
}

void SlidingWindowCounter::rotateIfNeeded(const std::chrono::steady_clock::time_point &now)
{
    using namespace std::chrono;
    auto elapsed = now - last_tick_;
    auto steps = duration_cast<milliseconds>(elapsed).count() / bucket_duration_.count();
    if (steps <= 0)
        return;
    if ((size_t)steps >= bucket_count_)
    {
        std::fill(buckets_.begin(), buckets_.end(), 0);
        current_index_ = 0;
        last_tick_ = now;
        return;
    }
    for (size_t i = 0; i < (size_t)steps; ++i)
    {
        current_index_ = (current_index_ + 1) % bucket_count_;
        buckets_[current_index_] = 0;
    }
    last_tick_ += milliseconds(steps * bucket_duration_.count());
}

bool SlidingWindowCounter::allow()
{
    std::lock_guard<std::mutex> lg(m_);
    auto now = clock_->now();
    rotateIfNeeded(now);
    size_t sum = std::accumulate(buckets_.begin(), buckets_.end(), (size_t)0);
    if (sum < max_requests_)
    {
        buckets_[current_index_] += 1;
        return true;
    }
    return false;
}