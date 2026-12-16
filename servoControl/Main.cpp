/**
 * @file   Main.cpp
 * @author Ian Oliva
 * @brief  Controls the spider, defining a walk cycle and navigating the spider towards the light sensor with the brightest input
 */

#include <unistd.h>
#include <iostream>
#include <limits>
#include "MMap.h"
#include "Motor.h"
#include "SpiderLeg.h"
#include "Gait.h"
#include "LightAlignment.h"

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
	const int rightDir = turnRight == 1 ? -1 : 1;
	const int leftDir = turnLeft == 1 ? -1 : 1;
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

//ORDER OF LEGS: {FRONT_RIGHT, MID_RIGHT, BACK_RIGHT, FRONT_LEFT, MID_LEFT, BACK_LEFT}
//ORDER OF JOINTS: {HIP, KNEE, ANKLE}

RobotLegs::RobotLegs(MMap* m_map) : legs{
		new SpiderLeg(m_map, 0,1,2),
		new SpiderLeg(m_map, 3,4,5),
		new SpiderLeg(m_map, 6,7,8),
		new SpiderLeg(m_map, 9,10,11),
		new SpiderLeg(m_map, 12,13,14),
		new SpiderLeg(m_map, 15,16,17)
} {
	stand();
}

void RobotLegs::stand() {
	setFrame(legs, 4);
}

RobotLegs::~RobotLegs() {
	for (SpiderLeg* leg : legs) delete leg;
}

int main(int argc, char *argv[]) {
	// Check options before creating motors, including for a dry run.
	if (argc != 1) return runLightAlignment(argc, argv);

	cout << "\nProgram Starting...!" << endl;
	MMap m_map;
	if (!m_map.isMapped()) return 1;

	RobotLegs robot(&m_map);
	SpiderLeg** legs = robot.legs;

	int stepsToWalk, movementOption;

	cout << "How many steps do you want the spider to walk? ";
	if (!(cin >> stepsToWalk) || stepsToWalk < 1 ||
	    stepsToWalk > numeric_limits<int>::max() / 4) return 2;

	cout << "Should the robot walk forwards (1) Backwards (2) Turn left (3) or Turn right (4) ";
	if (!(cin >> movementOption) || movementOption < 1 || movementOption > 4) return 2;

	

	switch (movementOption) {
		case 1:
			forward(legs, stepsToWalk);
			break;
		case 2:
			backward(legs, stepsToWalk);
			break;
		case 3:
			turnLeft(legs, stepsToWalk);
			break;
		case 4:
			turnRight(legs, stepsToWalk);
			break;
	}
	setFrame(legs, 4);
	cout << "Terminating..." << endl;
	return 0;
}
