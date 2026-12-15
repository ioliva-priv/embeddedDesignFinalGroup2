 /**
 * @file   MovingAverage.cpp
 * @Author Yuri Platonoff
 * @date   Modified on: 12/10/2026
 * @brief  Calculates a moving average on sensor inputs
 *
 * Updates the running average as new ADC readings arrive, 
 * replacing the oldest sample when the window is full.
 */

#include "MovingAverage.h"

// A separate MovingAverage instance per channel keeps sensor histories apart.

// Adapted from the running sum in EECE2140 SensorData::movingAverage().
double MovingAverage::push(std::uint16_t reading) noexcept {
    if (count == windowSize) {
        sum -= samples[next];  // Reuse the slot holding the oldest sample.
    } else {
        ++count;  // During startup, average only the samples we've received.
    }

    samples[next] = reading;
    sum += reading;
    next = (next + 1) % windowSize;
    return static_cast<double>(sum) / count;
}
