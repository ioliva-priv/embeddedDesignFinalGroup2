 /**
 * @file   MovingAverage.h
 * @Author Yuri Platonoff
 * @date   Modified on: 12/10/2026
 * @brief  Calculates a moving average on sensor inputs
 *
 * Declares a three-sample moving-average filter 
 * for one photoresistor channel.
 */

#ifndef MOVING_AVERAGE_H
#define MOVING_AVERAGE_H

#include <cstddef>
#include <cstdint>

// Keep one instance per photoresistor. No board I/O is done here.
class MovingAverage {
public:
    // Add one ADC reading and return the average of up to three readings.
    double push(std::uint16_t reading) noexcept;

private:
    static constexpr std::size_t windowSize = 3;
    std::uint16_t samples[windowSize] = {};
    std::size_t next = 0;
    std::size_t count = 0;
    std::uint32_t sum = 0;
};

#endif
