/**
 * @file   Main.cpp
 * @brief  Tests the Spider robot rc servo movements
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
			break;
	}
}

int main(int argc, char *argv[]){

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

	for(int i = 0; i < 6; i++) {
		legs[i]->Reset();
	}
	sleep(1);

	
	int phase = 0;
	int stepsToWalk;
	cout << "How many steps do you want the spider to walk? ";
	cin >> stepsToWalk;

	cout << "Should the robot walk forwards (1) Backwards (2) Turn left (3) or Turn right (4)"

	for(int i = 0; i < ; i++) {
		setFrame(legs, i % stepsToWalk * 4, 1, 0, 0);
		//cout << "Enter phase num" << endl;
		//cin >> phase;
		//setFrame(legs, phase);
		//cout << "Setting to phase " << phase << "..." << endl;
		//sleep(1);
	}

	cout << "Terminating..." << endl;



	// int prevButtons = 00;
	// int currentButtons = 00;
	// while(1) { 
	// 	prevButtons = currentButtons;
	// 	currentButtons = ledControl->ReadButton(0) + (ledControl->ReadButton(1) << 1);
	// 	if (currentButtons != prevButtons) {
	// 		cout << currentButtons << endl;
	// 		switch (currentButtons) {
	// 			case 1:
	// 				angle -= 15;
	// 				break;
	// 			case 2:
	// 				angle += 15;
	// 				break;	
	// 			case 3:

	// 				return 0;
	// 		}

	// 		ankle -> Move(angle); 
	// 		ankle -> SetSpeed(50);
			
	// 		knee -> Move(angle); 
	// 		knee -> SetSpeed(50); 
			
	// 		hip -> Move(angle); 
	// 		hip -> SetSpeed(50); 
	// 	}
	// 	//sleep(1);
	// }	

	// detele dynamic objects

}	
