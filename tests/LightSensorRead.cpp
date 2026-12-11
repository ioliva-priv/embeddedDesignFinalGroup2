#include "../servoControl/LightSensors.h"
#include "../servoControl/MMap.h"

#include <chrono>
#include <cstring>
#include <iostream>
#include <thread>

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
        std::cout << "CH0=" << samples[0] << "  CH1=" << samples[1]
                  << "  CH2=" << samples[2] << "  CH3=" << samples[3]
                  << std::endl;
    }
}
