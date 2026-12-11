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

// On success, fills samples in ADC channel order (CH0 through CH3).
// On failure or while the ADC map is unknown, leaves samples unchanged.
bool readLightSensors(MMap& io, std::array<std::uint16_t, 4>& samples);

#endif
