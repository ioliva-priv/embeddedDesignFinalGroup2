 /**
 * @file   LightFilterTest.cpp
 * @Author Yuri Platonoff
 * @date   Modified on: 12/10/2026
 * @brief  Tests MovingAverage
 *
 * Uses simulated readings to test filter startup, spike 
 * smoothing, and independence across four channels.
 * 
 * Run locally using: clang++ -std=c++11 -Wall -Wextra servoControl/MovingAverage.cpp tests/LightFilterTest.cpp -o /tmp/light-filter-test /tmp/light-filter-test
 */

#include "../servoControl/MovingAverage.h"

#include <cmath>
#include <cstdlib>
#include <iostream>

namespace {
void expectNear(const char* test, double actual, double expected) {
    if (std::abs(actual - expected) > 0.000001) {
        std::cerr << test << ": expected " << expected
                  << ", got " << actual << '\n';
        std::exit(EXIT_FAILURE);
    }
}
}

int main() {
    MovingAverage channels[4];
    const std::uint16_t steady[4] = {800, 1000, 1400, 0};

    // One filter per channel; the first sample isn't diluted by empty slots.
    for (int ch = 0; ch < 4; ++ch) {
        expectNear("first sample", channels[ch].push(steady[ch]), steady[ch]);
        expectNear("steady sample", channels[ch].push(steady[ch]), steady[ch]);
    }

    expectNear("one spike is damped", channels[0].push(2000), 1200);
    for (int ch = 1; ch < 4; ++ch) {
        expectNear("other channels unchanged", channels[ch].push(steady[ch]),
                   steady[ch]);
    }
    expectNear("spike still in window", channels[0].push(800), 1200);
    expectNear("spike still in window", channels[0].push(800), 1200);
    expectNear("old spike removed", channels[0].push(800), 800);

    MovingAverage limits;
    expectNear("zero is a valid reading", limits.push(0), 0);
    expectNear("partial window uses two samples", limits.push(4095), 2047.5);
    expectNear("three-sample window", limits.push(4095), 2730);
    expectNear("full-scale steady reading", limits.push(4095), 4095);

    std::cout << "Light filter tests passed.\n";
}
