 /**
 * @file   LightDecision.cpp
 * @Author Yuri Platonoff
 * @date   Modified on: 12/10/2026
 * @brief  Legacy left/right rules and calibrated four-direction decisions.
 *
 * For alignment, follow calibrateSpiderLight() then decideCalibratedSpiderLight().
 * The first two rules below use raw ADC counts for older tests and comparisons.
 * Only LightAlignment.cpp maps a Behind reading to a right turn.
 */

#include "LightDecision.h"

#include <algorithm>
#include <cmath>

namespace {
// Raw readings and their averages must fit the 12-bit ADC range.
bool validAdcCount(double value) noexcept {
    return std::isfinite(value) && value >= 0 && value <= 4095;
}

// For both raw rules, a tie or a difference exactly on the boundary means stop.
LightDirection compareSides(double left, double right, double deadband) noexcept {
    const double difference = left - right;
    if (difference > deadband) return LightDirection::Left;
    if (difference < -deadband) return LightDirection::Right;
    return LightDirection::Stop;
}
}

// Original two-per-side layout. Compare the average on each side.

LightDirection decideLightDirection(const std::array<double, 4>& readings,
                                    const LightChannelMap& channels,
                                    const LightThresholds& thresholds) noexcept {
    if (!validAdcCount(thresholds.minimumLight) || !validAdcCount(thresholds.turnDeadband)) {
        return LightDirection::Stop;
    }

    // A missing, repeated, or out-of-range channel must not request a turn.
    std::array<bool, 4> seen = {};
    const std::size_t indices[] = {
        channels.left[0], channels.left[1], channels.right[0], channels.right[1]
    };
    for (std::size_t index : indices) {
        if (index >= readings.size() || seen[index] ||
            !validAdcCount(readings[index])) {
            return LightDirection::Stop;
        }
        seen[index] = true;
    }

    const double left = (readings[channels.left[0]] + readings[channels.left[1]]) / 2.0;
    const double right = (readings[channels.right[0]] + readings[channels.right[1]]) / 2.0;
    if (left < thresholds.minimumLight && right < thresholds.minimumLight) {
        return LightDirection::Stop;
    }

    return compareSides(left, right, thresholds.turnDeadband);
}

// Raw comparison printed as Decision by LightSensorRead. Front and back can
// detect a lamp, but this older rule only steers on the side channels.
LightDirection decideSpiderLightDirection(const std::array<double, 4>& readings) noexcept
{
    constexpr double minimumLight = 1500;
    constexpr double turnDeadband = 400;
    constexpr std::size_t leftChannel = 0;
    constexpr std::size_t rightChannel = 3;

    bool lampDetected = false;
    for (double reading : readings) {
        if (!validAdcCount(reading)) {
            return LightDirection::Stop;
        }
        lampDetected = lampDetected || reading >= minimumLight;
    }
    if (!lampDetected) return LightDirection::Stop;

    return compareSides(readings[leftChannel], readings[rightChannel], turnDeadband);
}

bool validSpiderLightCalibration(const SpiderLightCalibration& calibration) noexcept
{
    // A small direct-minus-ambient span would amplify noise during division.
    for (std::size_t ch = 0; ch < calibration.ambient.size(); ++ch) {
        const double low = calibration.ambient[ch];
        const double high = calibration.direct[ch];
        if (!validAdcCount(low) || !validAdcCount(high) ||
            high - low < minimumReferenceSpan) return false;
    }
    return true;
}

bool calibrateSpiderLight(const std::array<double, 4>& readings,
                          const SpiderLightCalibration& calibration,
                          std::array<double, 4>& corrected) noexcept
{
    if (!validSpiderLightCalibration(calibration)) return false;
    std::array<double, 4> result{};
    for (std::size_t ch = 0; ch < readings.size(); ++ch) {
        if (!validAdcCount(readings[ch])) {
            return false;
        }
        // Subtract room light, then divide by this sensor's own lamp response.
        // Zero means room light; 1.0 means its direct reference, not an ADC limit.
        const double low = calibration.ambient[ch];
        result[ch] = std::max(0.0, readings[ch] - low) / (calibration.direct[ch] - low);
    }
    corrected = result;
    return true;
}

SpiderLightDecision decideCalibratedSpiderLight(
    const std::array<double, 4>& corrected,
    SpiderLightDecision previous) noexcept
{
    using Decision = SpiderLightDecision;
    // Fractions of the direct-lamp reference. Tune these with print-only tests.
    constexpr double minimumLight = 0.15;
    constexpr double minimumSideDifference = 0.08;
    constexpr double centerSlope = 0.27;
    // Trial thresholds for starting or reversing near the front.
    constexpr double startDifference = 0.15;
    constexpr double startSlope = 0.50;
    double peak = 0;
    for (double reading : corrected) {
        if (!std::isfinite(reading) || reading < 0) return Decision::Stop;
        peak = std::max(peak, reading);
    }
    if (peak < minimumLight) return Decision::Stop;

    // CH0 left, CH1 back, CH2 front, CH3 right. Positive differences mean
    // left and front respectively. A negative forward value means rear light.
    const double lateral = corrected[0] - corrected[3];
    const double forward = corrected[2] - corrected[1];
    // A full step can carry the lamp across center. Require a larger error
    // to start or reverse than to keep moving in the same direction.
    double deadband = std::max(minimumSideDifference, centerSlope * std::abs(forward));
    const bool continuing = (previous == Decision::Left && lateral > 0) ||
        ((previous == Decision::Right || previous == Decision::Behind) && lateral < 0);
    if (forward > 0 && !continuing) {
        deadband = std::max(startDifference, startSlope * forward);
    }
    if (lateral > deadband) return Decision::Left;
    if (lateral < -deadband) return Decision::Right;
    // Check the rear only after ruling out a side turn. For example, a lamp
    // behind and to the left should steer left if the side signal is clear.
    if (forward < -minimumSideDifference) return Decision::Behind;
    return Decision::Stop;
}
