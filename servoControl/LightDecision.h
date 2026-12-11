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

// Indices into the four ADC readings, in physical left/right pairs.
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

#endif
