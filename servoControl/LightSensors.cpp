 /**
 * @file   LightSensors.cpp
 * @Author Yuri Platonoff
 * @date   Modified on: 12/10/2026
 * @brief  
 *
 * 
 */

#include "LightSensors.h"
#include "MMap.h"

bool readLightSensors(MMap& io, std::array<std::uint16_t, 4>& samples)
{
    // TODO: Check the robot's Quartus design for the ADC byte offsets
    // relative to the lightweight HPS-to-FPGA bridge.
    //   CH0: ADC block base + CH0 data offset
    //   CH1: ADC block base + CH1 data offset
    //   CH2: ADC block base + CH2 data offset
    //   CH3: ADC block base + CH3 data offset
    //
    // Once confirmed: check io.isMapped(), read each data register with
    // io.RegisterRead(offset), and extract its documented 12-bit sample.
    // Check whether the ADC also needs a start/ready check before reading.
    // Don't use the joystick draft's 0x80: the robot map uses it for PWM9.

    (void)io;
    (void)samples;
    return false;  // No live readings yet; don't treat zeros as real data.
}
