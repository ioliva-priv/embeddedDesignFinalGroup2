 /**
 * @file   LightSensors.h
 * @Author Yuri Platonoff
 * @date   Modified on: 12/10/2026
 * @brief  
 *
 * 
 */

#ifndef LIGHT_SENSORS_H
#define LIGHT_SENSORS_H

#include <array>
#include <cstdint>

class MMap;

// Call once after booting the matching Spider FPGA image (ADC base 0x160).
bool startLightSensors(MMap& io);

// Returns a fresh CH0–CH3 sample set, or leaves samples unchanged.
bool readLightSensors(MMap& io, std::array<std::uint16_t, 4>& samples);

#endif
