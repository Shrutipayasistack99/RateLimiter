#pragma once

#include <unordered_map>
#include <memory>
#include <string>
#include <shared_mutex>
#include <functional>

#include "RateLimiter.h"

class RateLimiterManager
{
public:
    using LimiterPtr = std::shared_ptr<IRateLimiter>;

    RateLimiterManager() = default;
    using FactoryFn = std::function<LimiterPtr(const std::string &key)>;

    void setFactory(FactoryFn f) { factory_ = std::move(f); }

    bool allow(const std::string &key);

private:
    LimiterPtr getOrCreate(const std::string &key);

    std::unordered_map<std::string, LimiterPtr> map_;
    std::shared_mutex m_;
    FactoryFn factory_;
};
