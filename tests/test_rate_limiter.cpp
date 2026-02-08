#include <iostream>
#include <thread>
#include <vector>
#include <cassert>

#include "FixedWindowLimiter.h"
#include "TokenBucketLimiter.h"
#include "SlidingWindowCounter.h"
#include "Clock.h"

void test_fixed_window_basic()
{
    MockClock clk;
    FixedWindowLimiter l(2, std::chrono::milliseconds(1000), std::make_shared<MockClock>(clk));
    // allow twice
    assert(l.allow() == true);
    assert(l.allow() == true);
    assert(l.allow() == false);
    // advance time 1 second
    clk.advance_ms(1000);
    assert(l.allow() == true);
}

void test_token_bucket_refill()
{
    MockClock clk;
    TokenBucketLimiter l(2.0, 1.0, std::make_shared<MockClock>(clk));
    assert(l.allow() == true);
    assert(l.allow() == true);
    assert(l.allow() == false);
    clk.advance_sec(1);
    // one token should be available
    assert(l.allow() == true);
}

void test_sliding_window_counter()
{
    MockClock clk;
    SlidingWindowCounter l(2, std::chrono::milliseconds(1000), 2, std::make_shared<MockClock>(clk));
    assert(l.allow() == true);
    assert(l.allow() == true);
    assert(l.allow() == false);
    clk.advance_ms(600);
    // still within window
    assert(l.allow() == false);
    clk.advance_ms(500);
    // window moved
    assert(l.allow() == true);
}
int main()
{
    test_fixed_window_basic();
    test_token_bucket_refill();
    test_sliding_window_counter();
    std::cout << "All tests passed\n";
    return 0;
}