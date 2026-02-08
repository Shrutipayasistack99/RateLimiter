#pragma once
#include <string>
#include <memory>

#include "Clock.h"

class IRateLimiter
{
public:
    explicit IRateLimiter(std::shared_ptr<IClock> clock = std::make_shared<SystemClock>()) : clock_(clock) {}
    virtual bool allow() = 0; // for single-key instance
    virtual ~IRateLimiter() = default;

protected:
    std::shared_ptr<IClock> clock_;
};