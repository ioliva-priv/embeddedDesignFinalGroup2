/**
 * @file   Main.cpp
 * @author Ian Oliva
 * @brief  Controls the spider, defining a walk cycle and navigating the spider towards the light sensor with the brightest input
 */

#include <stdio.h>
#include <stdint.h>
#include <unistd.h>
#include <string.h>
#include <time.h>
#include <iostream>
#include "MMap.h"
#include "Motor.h"
#include "LEDControl.h"
#include "SpiderLeg.h"

using namespace std;

const int LIFT_HEIGHT = 40;
const int HIP_MOVE = 30;

void step(int direction, int turnLeft, int turnRight, int steps = 1) {
	for(int i = 0; i < steps * 4; i++) {
		setFrame(legs, i % 4, direction, turnLeft, turnRight);
	}
}

void forward(int steps=1) {
	step(1, 0, 0, steps);
}
void backward(int steps=1) {
	step(-1, 0, 0, steps);
}
void turnLeft(int steps=1) {
	step(1, 1, 0, steps);
}
void turnRight(int steps=1) {
	step(1, 0, 1, steps);
}

void setFrame(SpiderLeg* legs[], int frame, int direction = 1, int turnLeft = 0,int turnRight = 0) {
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

int main(int argc, char *argv[]) {

	cout << "\nProgram Starting...!" << endl; 
	// Create necessary class objects
	MMap* m_map = new MMap();
	LEDControl* pio = new LEDControl(m_map);

	cout << "Got here" << endl;

	int numLegs = 6;


	//ORDER OF LEGS: {FRONT_RIGHT, MID_RIGHT, BACK_RIGHT, FRONT_LEFT, MID_LEFT, BACK_LEFT}
	//ORDER OF JOINTS: {HIP, KNEE, ANKLE}

	SpiderLeg* legs[numLegs] = {
		new SpiderLeg(m_map, 0,1,2),
		new SpiderLeg(m_map, 3,4,5),
		new SpiderLeg(m_map, 6,7,8),
		new SpiderLeg(m_map, 9,10,11),
		new SpiderLeg(m_map, 12,13,14),
		new SpiderLeg(m_map, 15,16,17)
	};

	setFrame(legs, 4);

	int stepsToWalk, movementOption;

	int direction, turnLeft, turnRight;

	cout << "How many steps do you want the spider to walk? ";
	cin >> stepsToWalk;

	cout << "Should the robot walk forwards (1) Backwards (2) Turn left (3) or Turn right (4)"
	cin >> movementOption;

	switch (movementOption) {
		case 1:
			direction = 1; 
			turnLeft = 0;
			turnRight = 0;
			break;
		case 2:
			direction = -1;
			turnLeft = 0;
			turnRight = 0;
			break;
		case 3:
			direction = 1;
			turnLeft = 1;
			turnRight = 0;
			break;
		case 4:
			direction = 1;
			turnLeft = 0;
			turnRight = 1;
			break;
	}
	
	for(int i = 0; i < stepsToWalk; i++) {
		forward(stepsToWalk);
	}

	cout << "Terminating..." << endl;
	delete[] legs;
}	
