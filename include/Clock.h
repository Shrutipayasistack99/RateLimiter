#pragma once
#include <chrono>

struct IClock
{
    using time_point = std::chrono::steady_clock::time_point;
    virtual time_point now() const = 0;
    virtual ~IClock() = default;
};

struct SystemClock : public IClock
{
    time_point now() const override { return std::chrono::steady_clock::now(); }
};

struct MockClock : public IClock
{
    std::chrono::steady_clock::time_point t;
    MockClock() : t(std::chrono::steady_clock::now()) {}
    time_point now() const override { return t; }
    void advance_ms(long long ms) { t += std::chrono::milliseconds(ms); }
    void advance_sec(long long s) { t += std::chrono::seconds(s); }
};