#include "LightAlignment.h"
#include "Gait.h"
#include "LightCalibrationInput.h"
#include "MovingAverage.h"

#include <cstring>
#include <iostream>
#include <unistd.h>

namespace {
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
    decision = decideCalibratedSpiderLight(corrected);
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
    if (!readDecision(direction)) return 1;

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

    if (dryRun || direction == SpiderLightDecision::Stop) {
        printDecision(direction);
        return 0;
    }

    RobotLegs robot(&io);
    constexpr int maxTurns = 6;
    for (int turns = 0; turns < maxTurns; ++turns) {
        // Recheck after initialization and after each completed turn.
        if (!readDecision(direction)) return 1;
        printDecision(direction);
        switch (direction) {
            case SpiderLightDecision::Stop: return 0;
            case SpiderLightDecision::Left: turnLeft(robot.legs, 1); break;
            case SpiderLightDecision::Right:
            // Directly behind has no natural left/right choice. Start right,
            // then let the next fresh reading decide the next turn.
            case SpiderLightDecision::Behind: turnRight(robot.legs, 1); break;
        }
    }
    std::cout << "Turn limit reached; stopped.\n";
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
