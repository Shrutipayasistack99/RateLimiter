#include "RateLimiterManager.h"
#include "FixedWindowLimiter.h"

#include <chrono>

bool RateLimiterManager::allow(const std::string &key)
{
    auto limiter = getOrCreate(key);
    return limiter->allow();
}

RateLimiterManager::LimiterPtr RateLimiterManager::getOrCreate(const std::string &key)
{
    //shared lock for lookup
    {
        std::shared_lock<std::shared_mutex> sl(m_);
        auto it = map_.find(key);
        if (it != map_.end())
            return it->second;
    }

    //upgrade to exclusive lock to create the limiter
    std::unique_lock<std::shared_mutex> ul(m_);
    //Check again in case another thread created it
    auto it = map_.find(key);
    if (it != map_.end())
        return it->second;

    LimiterPtr created;
    if (factory_)
    {
        created = factory_(key);
    }

    //FixedWindowLimiter 10 requests per 1 second
    if (!created)
    {
        created = std::make_shared<FixedWindowLimiter>(
            10u, std::chrono::milliseconds(1000));
    }

    map_.emplace(key, created);
    return created;
}
