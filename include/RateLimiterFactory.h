#pragma once
#include <memory>
#include <string>
#include "RateLimiter.h"

class RateLimiterFactory
{
public:
    enum class Type
    {
        FIXED_WINDOW,
        TOKEN_BUCKET,
        SLIDING_WINDOW
    };
    static std::shared_ptr<IRateLimiter> create(Type t, const std::string &config, std::shared_ptr<IClock> clock = std::make_shared<SystemClock>());
};