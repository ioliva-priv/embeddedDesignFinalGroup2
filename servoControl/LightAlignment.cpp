#include "LightAlignment.h"
#include "Gait.h"
#include "LightCalibrationInput.h"
#include "MovingAverage.h"

#include <csignal>
#include <cstring>
#include <iostream>
#include <unistd.h>

namespace {
volatile std::sig_atomic_t stopRequested = 0;
void requestStop(int) { stopRequested = 1; }

bool sampleDirection(MMap& io, const SpiderLightCalibration& calibration,
                     SpiderLightDecision& decision)
{
    // Start a fresh three-sample window after each turn, with no old heading data.
    std::array<MovingAverage, 4> filters{};
    std::array<double, 4> filtered{}, corrected{};
    std::array<std::uint16_t, 4> samples{};
    // Only combine samples when all four channels report new ADC values.
    // If the board stops supplying samples, return false rather than turn blind.
    int fresh = 0;
    for (int attempt = 0; attempt < 20 && fresh < 3; ++attempt) {
        usleep(100 * 1000);
        if (!readLightSensors(io, samples)) continue;
        for (std::size_t ch = 0; ch < samples.size(); ++ch) {
            filtered[ch] = filters[ch].push(samples[ch]);
        }
        ++fresh;
    }
    if (fresh < 3 || !calibrateSpiderLight(filtered, calibration, corrected)) return false;
    // Use the last decision to prevent small reversals after crossing center.
    decision = decideCalibratedSpiderLight(corrected, decision);
    return true;
}

int alignToLight(MMap& io, bool dryRun)
{
    // Capture room light and one direct reference per sensor on this run.
    // This keeps a brighter room or a more sensitive sensor from skewing the turn.
    SpiderLightCalibration calibration{};
    if (!startLightSensors(io) ||
        !light_calibration_input::collectCalibration(io, calibration)) {
        std::cerr << "Could not start or calibrate light sensors. No turn commanded.\n";
        return 1;
    }

    const auto readDecision = [&](SpiderLightDecision& direction) {
        if (sampleDirection(io, calibration, direction)) return true;
        std::cerr << "Missing fresh light readings. No next turn commanded.\n";
        return false;
    };

    SpiderLightDecision direction = SpiderLightDecision::Stop;
    std::cout << "Place the lamp at the test position, then press Enter." << std::endl;
    std::string line;
    if (!std::getline(std::cin, line)) return 1;

    const auto printDecision = [](SpiderLightDecision value) {
        switch (value) {
            case SpiderLightDecision::Behind:
                std::cout << "Behind -> Right (one turn cycle)\n"; break;
            case SpiderLightDecision::Left:
                std::cout << "Left -> Left (one turn cycle)\n"; break;
            case SpiderLightDecision::Right:
                std::cout << "Right -> Right (one turn cycle)\n"; break;
            case SpiderLightDecision::Stop:
                std::cout << "Stop: centered or no light detected.\n"; break;
        }
    };

    // A dry run makes exactly one decision and never constructs a motor.
    if (dryRun) {
        if (!readDecision(direction)) return 1;
        printDecision(direction);
        return 0;
    }

    if (std::signal(SIGINT, requestStop) == SIG_ERR) return 1;
    std::cout << "Tracking until Ctrl+C." << std::endl;
    // Wait for a valid reading before powering up the gait. A centered or
    // dark start still monitors the sensors for the lamp to move.
    if (!readDecision(direction)) return 1;
    if (stopRequested) return 0;

    // The preflight reading did not command a turn.
    direction = SpiderLightDecision::Stop;
    RobotLegs robot(&io);
    bool turning = false;
    while (!stopRequested) {
        // Recheck after initialization, after turns and while standing still.
        if (!readDecision(direction)) return 1;
        if (stopRequested) break;
        printDecision(direction);
        if (direction == SpiderLightDecision::Stop) {
            if (turning) robot.stand();
            turning = false;
            continue;
        }

        if (direction == SpiderLightDecision::Left) turnLeft(robot.legs, 1);
        else turnRight(robot.legs, 1); // Right or Behind
        turning = true;
    }
    return 0;
}
}

int runLightAlignment(int argc, char* argv[])
{
    // Verify the image flag before opening /dev/mem or enabling the ADC.
    const bool align = (argc == 3 || argc == 4)
        && std::strcmp(argv[1], "--align-light") == 0
        && std::strcmp(argv[2], "--spider-adc-0x160") == 0
        && (argc == 3 || std::strcmp(argv[3], "--dry-run") == 0);
    if (!align) {
        std::cerr << "Usage: " << argv[0]
                  << " [--align-light --spider-adc-0x160 [--dry-run]]\n";
        return 2;
    }

    MMap io;
    if (!io.isMapped()) return 1;
    return alignToLight(io, argc == 4);
}
