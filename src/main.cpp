#include <iostream>
#include <thread>
#include <vector>

#include "RateLimiterManager.h"
#include "FixedWindowLimiter.h"
#include "TokenBucketLimiter.h"
#include "SlidingWindowCounter.h"

int main()
{
    RateLimiterManager manager;
    manager.setFactory([](const std::string &key) -> RateLimiterManager::LimiterPtr
                       {
if (key.find("tb") != std::string::npos) {
return std::make_shared<TokenBucketLimiter>(5.0, 1.0);
}
if (key.find("sl") != std::string::npos) {
return std::make_shared<SlidingWindowCounter>(20, std::chrono::milliseconds(1000), 10);
}
return std::make_shared<FixedWindowLimiter>(3, std::chrono::milliseconds(1000)); });

    std::string key = "user:1";
    for (int i = 0; i < 6; ++i)
    {
        bool ok = manager.allow(key);
        std::cout << "Request " << i << " -> " << (ok ? "allowed" : "rejected") << "\n";
    }

    return 0;
}