 /**
 * @file   LightDecisionTest.cpp
 * @Author Yuri Platonoff
 * @date   Modified on: 12/10/2026
 * @brief  
 *
 * Tests turning and stopping with simulated readings, 
 * both with and without the moving-average filter.
 * 
 * Run locally using: clang++ -std=c++11 -Wall -Wextra servoControl/MovingAverage.cpp servoControl/LightDecision.cpp tests/LightDecisionTest.cpp -o /tmp/light-decision-test && /tmp/light-decision-test
 */

#include "../servoControl/LightDecision.h"
#include "../servoControl/MovingAverage.h"

#include <cstdlib>
#include <iostream>
#include <limits>

namespace {
const char* label(LightDirection direction) {
    switch (direction) {
        case LightDirection::Left: return "LEFT";
        case LightDirection::Right: return "RIGHT";
        case LightDirection::Stop: return "STOP";
    }
    return "UNKNOWN";
}

void expectDirection(const char* test, LightDirection actual, LightDirection expected) {
    if (actual != expected) {
        std::cerr << test << ": expected " << label(expected)
                  << ", got " << label(actual) << '\n';
        std::exit(EXIT_FAILURE);
    }
    std::cout << test << ": " << label(actual) << '\n';
}
}

int main() {
    using Direction = LightDirection;
    // These are test inputs, not confirmed DE10 wiring or calibration.
    const LightChannelMap map = {{0, 1}, {2, 3}};
    const LightThresholds thresholds = {600, 100};
    const auto decide = [&](const std::array<double, 4>& readings) {
        return decideLightDirection(readings, map, thresholds);
    };

    expectDirection("brighter on left", decide({{1100, 1050, 800, 850}}), Direction::Left);
    expectDirection("brighter on right", decide({{850, 800, 1050, 1100}}), Direction::Right);
    expectDirection("nearly equal", decide({{910, 900, 850, 850}}), Direction::Stop);
    expectDirection("both sides dark", decide({{400, 400, 150, 150}}), Direction::Stop);
    expectDirection("at left threshold", decide({{1000, 1000, 900, 900}}), Direction::Stop);
    expectDirection("at right threshold", decide({{900, 900, 1000, 1000}}), Direction::Stop);

    const LightChannelMap swapped = {{2, 3}, {0, 1}};
    expectDirection("remapped channels",
                    decideLightDirection({{1100, 1100, 800, 800}}, swapped, thresholds),
                    Direction::Right);
    const LightChannelMap invalid = {{0, 1}, {2, 4}};
    expectDirection("invalid channel map",
                    decideLightDirection({{1100, 1100, 800, 800}}, invalid, thresholds),
                    Direction::Stop);
    const LightChannelMap repeated = {{0, 1}, {1, 2}};
    expectDirection("repeated channel",
                    decideLightDirection({{1300, 1000, 800, 800}}, repeated, thresholds),
                    Direction::Stop);
    expectDirection("invalid ADC reading", decide({{800, 800, 4096, 800}}), Direction::Stop);
    expectDirection("missing ADC reading",
                    decide({{800, 800, std::numeric_limits<double>::quiet_NaN(), 800}}),
                    Direction::Stop);

    // Exercise the calibrated path used by the robot with unequal sensor gains.
    using Decision = SpiderLightDecision;
    const SpiderLightCalibration calibration = {{100, 200, 300, 400}, {600, 1200, 1800, 2400}};
    const auto checkSpider = [&](const char* name, std::array<double, 4> raw, Decision expected) {
        std::array<double, 4> corrected{};
        if (!calibrateSpiderLight(raw, calibration, corrected) ||
            decideCalibratedSpiderLight(corrected) != expected) {
            std::cerr << "Failed calibrated case: " << name << std::endl;
            std::exit(EXIT_FAILURE);
        }
    };
    checkSpider("ambient", {100, 200, 300, 400}, Decision::Stop);
    checkSpider("rear", {100, 1200, 300, 400}, Decision::Behind);
    checkSpider("left rear", {600, 1200, 300, 400}, Decision::Left);
    checkSpider("right", {100, 200, 300, 2400}, Decision::Right);
    checkSpider("front with slight side light", {200, 200, 1800, 400}, Decision::Stop);

    MovingAverage filters[4];
    const auto filter = [&](const std::array<std::uint16_t, 4>& frame) {
        std::array<double, 4> result = {};
        for (std::size_t i = 0; i < frame.size(); ++i) result[i] = filters[i].push(frame[i]);
        return result;
    };

    const std::array<std::uint16_t, 4> steady = {{900, 900, 900, 900}};
    for (int i = 0; i < 3; ++i) filter(steady);
    expectDirection("spike without filter", decide({{1200, 900, 900, 900}}), Direction::Left);
    expectDirection("spike with filter", decide(filter({{1200, 900, 900, 900}})), Direction::Stop);
    for (int i = 0; i < 3; ++i) {
        expectDirection("after spike", decide(filter(steady)), Direction::Stop);
    }

    const std::array<std::uint16_t, 4> brighterRight = {{900, 900, 1200, 1200}};
    filter(brighterRight);
    filter(brighterRight);
    expectDirection("sustained light on right", decide(filter(brighterRight)), Direction::Right);

    std::cout << "Light decision tests passed.\n";
}
