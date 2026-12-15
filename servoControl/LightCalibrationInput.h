#ifndef LIGHT_CALIBRATION_INPUT_H
#define LIGHT_CALIBRATION_INPUT_H

#include "LightDecision.h"
#include "LightSensors.h"

#include <chrono>
#include <iostream>
#include <string>
#include <thread>

// Shared by the print-only sensor reader and the movement program so they
// use the same prompts and the same calibration method.
namespace light_calibration_input {
inline bool captureReference(MMap& io, const char* instruction, std::array<double, 4>& average)
{
    constexpr unsigned int sampleCount = 15;
    std::cout << instruction << " Then press Enter." << std::endl;
    std::string line;
    if (!std::getline(std::cin, line)) return false;

    // Average a stationary lamp position across 15 complete ADC samples.
    average.fill(0);
    unsigned int captured = 0;
    std::array<std::uint16_t, 4> samples{};
    for (unsigned int attempt = 0; attempt < 50 && captured < sampleCount; ++attempt) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        if (!readLightSensors(io, samples)) continue;
        for (std::size_t ch = 0; ch < samples.size(); ++ch) average[ch] += samples[ch];
        ++captured;
    }
    if (captured != sampleCount) {
        std::cerr << "Too few fresh ADC samples to calibrate. Check the FPGA image.\n";
        return false;
    }
    for (double& value : average) value /= sampleCount;
    std::cout << "Captured CH0–CH3: " << average[0] << ", " << average[1] << ", "
              << average[2] << ", " << average[3] << std::endl;
    return true;
}

inline bool collectCalibration(MMap& io, SpiderLightCalibration& calibration)
{
    if (!captureReference(io, "Turn the test lamp off; leave the room lights as-is.",
                          calibration.ambient)) return false;
    const char* positions[] = {"LEFT (CH0)", "BACK (CH1)", "FRONT (CH2)", "RIGHT (CH3)"};
    for (std::size_t ch = 0; ch < calibration.direct.size(); ++ch) {
        const std::string prompt = std::string("Aim the lamp directly at ") + positions[ch] +
            " at the same distance as the other direct readings; hold it steady.";
        std::array<double, 4> reference{};
        if (!captureReference(io, prompt.c_str(), reference)) return false;
        // Use only the sensor we aimed at as that channel's full-light reference.
        calibration.direct[ch] = reference[ch];
        if (calibration.direct[ch] - calibration.ambient[ch] < minimumReferenceSpan) {
            std::cerr << positions[ch] << " did not rise at least " << minimumReferenceSpan
                      << " counts above ambient. "
                         "Check the lamp position and rerun calibration.\n";
            return false;
        }
    }
    return validSpiderLightCalibration(calibration);
}
}

#endif
