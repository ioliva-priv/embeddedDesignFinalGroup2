/**
 * @file   Main.cpp
 * @author Ian Oliva
 * @brief  Controls the spider, defining a walk cycle and navigating the spider towards the light sensor with the brightest input
 */

#include <unistd.h>
#include <cstring>
#include <iostream>
#include <limits>
#include "MMap.h"
#include "Motor.h"
#include "SpiderLeg.h"
#include "LightDecision.h"
#include "LightCalibrationInput.h"
#include "MovingAverage.h"

using namespace std;

const int LIFT_HEIGHT = 40;
const int HIP_MOVE = 30;

// A turn uses the same four gait frames as a walk. The wrappers select
// which side reverses its hip swing; they do not decide where the light is.
void setFrame(SpiderLeg* legs[], int frame, int direction = 1, int turnLeft = 0, int turnRight = 0);

void step(SpiderLeg* legs[], int direction, int turnLeft, int turnRight, int steps = 1) {
	for(int i = 0; i < steps * 4; i++) {
		setFrame(legs, i % 4, direction, turnLeft, turnRight);
	}
}

void forward(SpiderLeg* legs[], int steps=1) {
	step(legs, 1, 0, 0, steps);
}
void backward(SpiderLeg* legs[], int steps=1) {
	step(legs, -1, 0, 0, steps);
}
void turnLeft(SpiderLeg* legs[], int steps=1) {
	step(legs, 1, 1, 0, steps);
}
void turnRight(SpiderLeg* legs[], int steps=1) {
	step(legs, 1, 0, 1, steps);
}

void setFrame(SpiderLeg* legs[], int frame, int direction, int turnLeft, int turnRight) {
	const int leftDir = turnRight == 1 ? -1 : 1;
	const int rightDir = turnLeft == 1 ? -1 : 1;
	switch(frame) {
		case 0:
			legs[FRONT_RIGHT]->MoveJoint(KNEE, 0);
			legs[BACK_RIGHT]->MoveJoint(KNEE, 0);
			legs[MID_LEFT]->MoveJoint(KNEE, 0);
			
			usleep(600*1000);

			legs[MID_RIGHT]->MoveJoint(KNEE, -LIFT_HEIGHT);
			legs[FRONT_LEFT]->MoveJoint(KNEE, LIFT_HEIGHT);
			legs[BACK_LEFT]->MoveJoint(KNEE, LIFT_HEIGHT);
			
			usleep(150*1000);

			break;
		case 1:
			legs[FRONT_RIGHT]->MoveJoint(HIP, HIP_MOVE * direction * rightDir);
			legs[BACK_RIGHT]->MoveJoint(HIP, HIP_MOVE * direction * rightDir);
			legs[MID_LEFT]->MoveJoint(HIP, -HIP_MOVE * direction * leftDir);

			legs[MID_RIGHT]->MoveJoint(HIP, -HIP_MOVE * direction * rightDir);
			legs[FRONT_LEFT]->MoveJoint(HIP, HIP_MOVE * direction * leftDir);
			legs[BACK_LEFT]->MoveJoint(HIP, HIP_MOVE * direction * leftDir);

			usleep(700*1000);

			break;
		case 2:
			legs[MID_RIGHT]->MoveJoint(KNEE, 0);
			legs[FRONT_LEFT]->MoveJoint(KNEE, 0);
			legs[BACK_LEFT]->MoveJoint(KNEE, 0);
			
			usleep(600*1000);

			legs[FRONT_RIGHT]->MoveJoint(KNEE, -LIFT_HEIGHT);
			legs[BACK_RIGHT]->MoveJoint(KNEE, -LIFT_HEIGHT);
			legs[MID_LEFT]->MoveJoint(KNEE, LIFT_HEIGHT);
			
			usleep(150*1000);
			break;
		case 3:
			legs[FRONT_RIGHT]->MoveJoint(HIP, -HIP_MOVE * direction * rightDir);
			legs[BACK_RIGHT]->MoveJoint(HIP, -HIP_MOVE * direction * rightDir);
			legs[MID_LEFT]->MoveJoint(HIP, HIP_MOVE * direction * leftDir);

			legs[MID_RIGHT]->MoveJoint(HIP, HIP_MOVE * direction * rightDir);
			legs[FRONT_LEFT]->MoveJoint(HIP, -HIP_MOVE * direction * leftDir);
			legs[BACK_LEFT]->MoveJoint(HIP, -HIP_MOVE * direction * leftDir);
			
			usleep(700*1000);
			break;
		case 4:
			for(int i = 0; i < 6; i++) {
				legs[i]->Reset();
			}
			usleep(700*1000);
			break;
	}
}

namespace {
// Own the six legs and keep their motor objects alive while the gait runs.
// Dry run never constructs this object, so it cannot initialize the servos.
class RobotLegs {
public:
    SpiderLeg* legs[6];

    explicit RobotLegs(MMap& io) : legs{
        new SpiderLeg(&io, 0, 1, 2), new SpiderLeg(&io, 3, 4, 5),
        new SpiderLeg(&io, 6, 7, 8), new SpiderLeg(&io, 9, 10, 11),
        new SpiderLeg(&io, 12, 13, 14), new SpiderLeg(&io, 15, 16, 17)}
    {
        setFrame(legs, 4);
    }

    ~RobotLegs() {
        for (SpiderLeg* leg : legs) delete leg;
    }

    // Frame 3 leaves this tripod lifted. Put it down before sampling again.
    void plantFeet() {
        legs[FRONT_RIGHT]->MoveJoint(KNEE, 0);
        legs[BACK_RIGHT]->MoveJoint(KNEE, 0);
        legs[MID_LEFT]->MoveJoint(KNEE, 0);
        usleep(600 * 1000);
    }
};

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

    RobotLegs robot(io);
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
        robot.plantFeet();
    }
    std::cout << "Turn limit reached; stopped.\n";
    return 0;
}
}

int main(int argc, char* argv[])
{
    // No arguments keeps the manual program. The explicit image flag is
    // required before the light mode writes to the ADC control register.
    const bool align = (argc == 3 || argc == 4)
        && std::strcmp(argv[1], "--align-light") == 0
        && std::strcmp(argv[2], "--spider-adc-0x160") == 0
        && (argc == 3 || std::strcmp(argv[3], "--dry-run") == 0);
    if (argc != 1 && !align) {
        std::cerr << "Usage: " << argv[0]
                  << " [--align-light --spider-adc-0x160 [--dry-run]]\n";
        return 2;
    }

    MMap io;
    if (!io.isMapped()) return 1;
    if (align) return alignToLight(io, argc == 4);

    int stepsToWalk = 0, movementOption = 0;
    std::cout << "How many steps do you want the spider to walk? ";
    if (!(std::cin >> stepsToWalk) || stepsToWalk < 1 ||
        stepsToWalk > std::numeric_limits<int>::max() / 4) return 2;
    std::cout << "Forward (1), backward (2), left (3), or right (4)? ";
    if (!(std::cin >> movementOption) || movementOption < 1 || movementOption > 4) return 2;
    RobotLegs robot(io);
    switch (movementOption) {
        case 1: forward(robot.legs, stepsToWalk); break;
        case 2: backward(robot.legs, stepsToWalk); break;
        case 3: turnLeft(robot.legs, stepsToWalk); break;
        case 4: turnRight(robot.legs, stepsToWalk); break;
    }
    return 0;
}
