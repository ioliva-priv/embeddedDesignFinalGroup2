// Run with cd ~
// g++ -std=c++11 -pthread servoControl/MMap.cpp servoControl/LightSensors.cpp servoControl/MovingAverage.cpp servoControl/LightDecision.cpp tests/LightSensorRead.cpp -o light-sensor-read && sudo ./light-sensor-read --spider-adc-0x160 --calibrate
#include "../servoControl/LightSensors.h"
#include "../servoControl/LightDecision.h"
#include "../servoControl/MovingAverage.h"
#include "../servoControl/MMap.h"

#include <chrono>
#include <cstring>
#include <iostream>
#include <string>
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

const char* directionName(SpiderLightDecision direction)
{
    switch (direction) {
        case SpiderLightDecision::Left: return "Left";
        case SpiderLightDecision::Right: return "Right";
        case SpiderLightDecision::Stop: return "Stop";
        case SpiderLightDecision::Behind: return "Behind";
    }
    return "Stop";
}

bool captureReference(MMap& io, const char* instruction, std::array<double, 4>& average)
{
    constexpr unsigned int sampleCount = 15;
    std::cout << instruction << " Then press Enter." << std::endl;
    std::string line;
    if (!std::getline(std::cin, line)) return false;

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

bool collectCalibration(MMap& io, SpiderLightCalibration& calibration)
{
    if (!captureReference(io, "Turn the test lamp off; leave the room lights as-is.",
                          calibration.ambient)) return false;
    const char* positions[] = {"LEFT (CH0)", "BACK (CH1)", "FRONT (CH2)", "RIGHT (CH3)"};
    for (std::size_t ch = 0; ch < calibration.direct.size(); ++ch) {
        const std::string prompt = std::string("Aim the lamp directly at ") + positions[ch] +
            " at the same distance as the other direct readings; hold it steady.";
        std::array<double, 4> reference{};
        if (!captureReference(io, prompt.c_str(), reference)) return false;
        calibration.direct[ch] = reference[ch];
        if (calibration.direct[ch] - calibration.ambient[ch] < 100) {
            std::cerr << positions[ch] << " did not rise at least 100 counts above ambient. "
                         "Check the lamp position and rerun calibration.\n";
            return false;
        }
    }
    return validSpiderLightCalibration(calibration);
}
}

int main(int argc, char* argv[])
{
    // Avoid even opening /dev/mem unless the operator confirms the image.
    const bool calibrating = argc == 3 && std::strcmp(argv[2], "--calibrate") == 0;
    if ((argc != 2 && !calibrating) || std::strcmp(argv[1], "--spider-adc-0x160") != 0) {
        std::cerr << "Boot the new Spider image with ADC base 0x160 first.\n"
                  << "Usage: light-sensor-read --spider-adc-0x160 [--calibrate]\n";
        return 2;
    }

    MMap io;
    if (!startLightSensors(io)) {
        std::cerr << "Could not start the ADC.\n";
        return 1;
    }

    SpiderLightCalibration calibration{};
    if (calibrating && !collectCalibration(io, calibration)) return 1;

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
                  << "  Decision=" << directionName(decision);
        if (calibrating) {
            std::array<double, 4> corrected{};
            if (!calibrateSpiderLight(filtered, calibration, corrected)) {
                std::cerr << "\nInvalid reading or calibration.\n";
                return 1;
            }
            std::cout << "  Cal=[" << corrected[0] << ", " << corrected[1]
                      << ", " << corrected[2] << ", " << corrected[3] << ']'
                      << "  CalDecision=" << directionName(decideCalibratedSpiderLight(corrected));
        }
        std::cout << std::endl;
    }
}
