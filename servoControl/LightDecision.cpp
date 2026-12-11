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
