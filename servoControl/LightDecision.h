 /**
 * @file   LightDecision.h
 * @Author Yuri Platonoff
 * @date   Modified on: 12/10/2026
 * @brief  Declarations
 *
 * Declares the turn directions, ADC channel mapping, and 
 * light thresholds used by the decision logic.
 */

#ifndef LIGHT_DECISION_H
#define LIGHT_DECISION_H

#include <array>
#include <cstddef>

enum class LightDirection { Left, Right, Stop };

// Legacy two-per-side setup. Each entry is an ADC index, not a reading.
// The calibrated Spider layout below does not use this map.
struct LightChannelMap {
    std::array<std::size_t, 2> left;
    std::array<std::size_t, 2> right;
};

// Thresholds are in ADC counts. Pick them using real sensor readings.
struct LightThresholds {
    double minimumLight;  // If both side averages are below this, stop.
    double turnDeadband;  // Don't turn unless the difference exceeds this.
};

// Assumes larger ADC readings mean brighter light and two sensors per side.
LightDirection decideLightDirection(const std::array<double, 4>& readings,
                                    const LightChannelMap& channels,
                                    const LightThresholds& thresholds) noexcept;

// Spider wiring: CH0 left, CH1 rear, CH2 front, CH3 right.
// Any channel can detect a lamp; only the side channels determine the turn.
LightDirection decideSpiderLightDirection(const std::array<double, 4>& readings) noexcept;

// Minimum rise in ADC counts required for each direct-lamp reference.
constexpr double minimumReferenceSpan = 100;

// Calibration values in ADC channel order: left, rear, front, right.
struct SpiderLightCalibration {
    std::array<double, 4> ambient;
    std::array<double, 4> direct;
};

// Behind describes the lamp position; it does not commit to a turn direction.
enum class SpiderLightDecision { Left, Right, Stop, Behind };

// Reject invalid/weak references rather than magnifying noise.
bool validSpiderLightCalibration(const SpiderLightCalibration& calibration) noexcept;
bool calibrateSpiderLight(const std::array<double, 4>& readings,
                          const SpiderLightCalibration& calibration,
                          std::array<double, 4>& corrected) noexcept;

// Expects ambient-subtracted readings scaled to each sensor's direct reference.
SpiderLightDecision decideCalibratedSpiderLight(
    const std::array<double, 4>& corrected,
    SpiderLightDecision previous = SpiderLightDecision::Stop) noexcept;

#endif
