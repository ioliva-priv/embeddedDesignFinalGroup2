 /**
 * @file   LightSensors.cpp
 * @Author Yuri Platonoff
 * @date   Modified on: 12/10/2026
 * @brief  Read four photoresistor channels from the Spider ADC.
 *
 * 
 */

#include "LightSensors.h"
#include "MMap.h"

namespace {
constexpr unsigned int adcBase = 0x160;
constexpr unsigned int autoUpdate = adcBase + 0x04;
constexpr unsigned int channelOffsets[] = {
    adcBase + 0x00, adcBase + 0x04, adcBase + 0x08, adcBase + 0x0C
};
// Bits 0-11 carry the measurement; bit 15 marks a fresh conversion.
constexpr unsigned int sampleMask = 0x0FFF;
constexpr unsigned int freshBit = 0x8000;
}

bool startLightSensors(MMap& io)
{
    if (!io.isMapped()) {
        return false;
    }

    // Writes here enable auto-update; reads here return CH1.
    // Only use with the matching Spider FPGA image.
    io.RegisterWrite(autoUpdate, 1);
    return true;
}

bool readLightSensors(MMap& io, std::array<std::uint16_t, 4>& samples)
{
    if (!io.isMapped()) {
        return false;
    }

    std::array<std::uint16_t, 4> newSamples{};
    bool allFresh = true;
    for (std::size_t channel = 0; channel < newSamples.size(); ++channel) {
        // Bit 15 means the channel was refreshed; the low 12 bits are the value.
        const auto word = static_cast<unsigned int>(
            io.RegisterRead(channelOffsets[channel]));
        if ((word & freshBit) == 0) {
            allFresh = false;
        }
        newSamples[channel] = static_cast<std::uint16_t>(word & sampleMask);
    }

    if (!allFresh) {
        return false;
    }
    // Only replace the caller's array when every channel was fresh.
    samples = newSamples;
    return true;
}
