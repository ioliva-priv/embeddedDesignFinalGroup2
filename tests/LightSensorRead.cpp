#include "../servoControl/LightSensors.h"
#include "../servoControl/LightDecision.h"
#include "../servoControl/MovingAverage.h"
#include "../servoControl/MMap.h"

#include <chrono>
#include <cstring>
#include <iostream>
#include <thread>

namespace {
const char* directionName(LightDirection direction)
{
    switch (direction) {
        case LightDirection::Left: return "Left";
        case LightDirection::Right: return "Right";
        case LightDirection::Stop: return "Stop";
    }
    return "Stop";
}
}

int main(int argc, char* argv[])
{
    // Avoid even opening /dev/mem unless the operator confirms the image.
    if (argc != 2 || std::strcmp(argv[1], "--spider-adc-0x160") != 0) {
        std::cerr << "Boot the new Spider image with ADC base 0x160 first.\n"
                  << "Usage: light-sensor-read --spider-adc-0x160\n";
        return 2;
    }

    MMap io;
    if (!startLightSensors(io)) {
        std::cerr << "Could not start the ADC.\n";
        return 1;
    }

    std::array<std::uint16_t, 4> samples{};
    std::array<MovingAverage, 4> filters{};
    unsigned int missed = 0;
    while (true) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        if (!readLightSensors(io, samples)) {
            if (++missed == 20) {
                std::cerr << "No fresh readings on all four channels. Check the "
                             "FPGA image, ADC base, and channel count.\n";
                return 1;
            }
            continue;
        }
        missed = 0;
        std::array<double, 4> filtered{};
        for (std::size_t channel = 0; channel < samples.size(); ++channel) {
            filtered[channel] = filters[channel].push(samples[channel]);
        }
        const auto decision = decideSpiderLightDirection(filtered);
        std::cout << "CH0=" << samples[0] << "  CH1=" << samples[1]
                  << "  CH2=" << samples[2] << "  CH3=" << samples[3]
                  << "  L-R=" << filtered[0] - filtered[3]
                  << "  Decision=" << directionName(decision) << std::endl;
    }
}
