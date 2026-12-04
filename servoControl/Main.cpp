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

int main(int argc, char *argv[]){

	cout << "\nProgram Starting...!" << endl; 
	// Create necessary class objects
	MMap *m_map = new MMap();
	LEDControl *pio = new LEDControl(m_map);
    Motor *ankle = new Motor(m_map, RF_ankle);
	Motor *knee = new Motor(m_map, RF_knee);
	Motor *hip = new Motor(m_map, RF_hip);

	SpiderLeg *rightFoot = new SpiderLeg(m_map, RF_ankle, RF_knee, RF_hip);

	for(int i = 0; i < 10; i++) {
		rightFoot->Reset();
		sleep(1);
		rightFoot->MoveJoint(1, -30);
		sleep(1);
		rightFoot->MoveJoint(0, +30);
		sleep(1);
		rightFoot->MoveJoint(2, +30);
		sleep(1);
		rightFoot->MoveJoint(0, 0);
		rightFoot->MoveJoint(1, 0);
		sleep(2);
	}

	delete ankle; delete knee; delete hip;
	delete pio;		
	delete m_map;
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
