 /**
 * @file   LightDecision.cpp
 * @Author Yuri Platonoff
 * @date   Modified on: 12/10/2026
 * @brief  Decision matrix
 *
 * Compares the filtered readings from the left and right 
 * sensors and returns LEFT, RIGHT, or STOP without moving 
 * the robot.
 */

#include "LightDecision.h"

#include <algorithm>
#include <cmath>

LightDirection decideLightDirection(const std::array<double, 4>& readings,
                                    const LightChannelMap& channels,
                                    const LightThresholds& thresholds) noexcept {
    if (!std::isfinite(thresholds.minimumLight) ||
        !std::isfinite(thresholds.turnDeadband) ||
        thresholds.minimumLight < 0 || thresholds.minimumLight > 4095 ||
        thresholds.turnDeadband < 0 || thresholds.turnDeadband > 4095) {
        return LightDirection::Stop;
    }

    // A missing, repeated, or out-of-range channel must not request a turn.
    std::array<bool, 4> seen = {};
    const std::size_t indices[] = {
        channels.left[0], channels.left[1], channels.right[0], channels.right[1]
    };
    for (std::size_t index : indices) {
        if (index >= readings.size() || seen[index] ||
            !std::isfinite(readings[index]) ||
            readings[index] < 0 || readings[index] > 4095) {
            return LightDirection::Stop;
        }
        seen[index] = true;
    }

    const double left = (readings[channels.left[0]] + readings[channels.left[1]]) / 2.0;
    const double right = (readings[channels.right[0]] + readings[channels.right[1]]) / 2.0;
    if (left < thresholds.minimumLight && right < thresholds.minimumLight) {
        return LightDirection::Stop;
    }

    const double difference = left - right;
    if (difference > thresholds.turnDeadband) return LightDirection::Left;
    if (difference < -thresholds.turnDeadband) return LightDirection::Right;
    return LightDirection::Stop;  // Includes exactly at either edge.
}

LightDirection decideSpiderLightDirection(const std::array<double, 4>& readings) noexcept
{
    constexpr double minimumLight = 1500;
    constexpr double turnDeadband = 400;
    constexpr std::size_t leftChannel = 0;
    constexpr std::size_t rightChannel = 3;

    bool lampDetected = false;
    for (double reading : readings) {
        if (!std::isfinite(reading) || reading < 0 || reading > 4095) {
            return LightDirection::Stop;
        }
        lampDetected = lampDetected || reading >= minimumLight;
    }
    if (!lampDetected) return LightDirection::Stop;

    const double difference = readings[leftChannel] - readings[rightChannel];
    if (difference > turnDeadband) return LightDirection::Left;
    if (difference < -turnDeadband) return LightDirection::Right;
    return LightDirection::Stop;
}

bool validSpiderLightCalibration(const SpiderLightCalibration& calibration) noexcept
{
    constexpr double minimumSpan = 100; // ADC counts, not a direction threshold.
    for (std::size_t ch = 0; ch < calibration.ambient.size(); ++ch) {
        const double low = calibration.ambient[ch];
        const double high = calibration.direct[ch];
        if (!std::isfinite(low) || !std::isfinite(high) ||
            low < 0 || high > 4095 || high - low < minimumSpan) return false;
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
        if (!std::isfinite(readings[ch]) || readings[ch] < 0 || readings[ch] > 4095) {
            return false;
        }
        const double low = calibration.ambient[ch];
        result[ch] = std::max(0.0, readings[ch] - low) / (calibration.direct[ch] - low);
    }
    corrected = result;
    return true;
}

SpiderLightDecision decideCalibratedSpiderLight(const std::array<double, 4>& corrected) noexcept
{
    using Decision = SpiderLightDecision;
    // Fractions of the direct-lamp reference. Tune these with print-only tests.
    constexpr double minimumLight = 0.15;
    constexpr double minimumSideDifference = 0.08;
    constexpr double centerSlope = 0.27; // Roughly a 15-degree cone in sensor space.
    double peak = 0;
    for (double reading : corrected) {
        if (!std::isfinite(reading) || reading < 0) return Decision::Stop;
        peak = std::max(peak, reading);
    }
    if (peak < minimumLight) return Decision::Stop;

    const double lateral = corrected[0] - corrected[3];
    const double forward = corrected[2] - corrected[1];
    const double deadband = std::max(minimumSideDifference, centerSlope * std::abs(forward));
    if (lateral > deadband) return Decision::Left;
    if (lateral < -deadband) return Decision::Right;
    if (forward < -minimumSideDifference) return Decision::Behind;
    return Decision::Stop;
}
