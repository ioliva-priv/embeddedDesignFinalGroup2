 /**
 * @file   Motor.cpp
 * @Author Richard, Modified by: John Kimani (j.kimani@northeastern.edu)
 * @date   Modified on: 11/01/2025
 * @brief  Process an RC Serco motor in the Terasic Spider
 *
 * Implements the Motor class that provides functions to operate
 * on the various rc servos on the Terasic Spider robot
 */
 
#include "Motor.h"
#include "RegisterMap.h"
#include <math.h>
#include <iostream>
#include <algorithm>
using namespace std;

/*
*	Constructor initializes the specified servo
*	with defualt values
*/
Motor::Motor(MMap* mio, int MonotrID)
{
	m_nMotorID = MonotrID;		// Motor ID (0-17) specifies rc servo to test
	motor_angle = 0.0;			// Angle [-90 to 90] degrees. 0.0 is the defualt
	motor_speed = DELAY_MAX; 	// Actual delay in cycles. Higher delay ==> slow speed
	mmio = mio;					// Memory map object for register access
	
	uint32_t duty_cycle = 75000;	// Neutral 0.0 degrees
	// 	Setup the PWM period, default (duty cycle=75000), default speed=1700 cycles
	mmio->RegisterWrite((szPWM_Base[m_nMotorID] + REG_TOTAL_DUR), PWM_PERIOD);
	mmio->RegisterWrite((szPWM_Base[m_nMotorID] + REG_HIGH_DUR), duty_cycle);
	mmio->RegisterWrite((szPWM_Base[m_nMotorID] + REG_ADJ_SPEED), motor_speed);
	mmio->RegisterWrite((szPWM_Base[m_nMotorID] + REG_ABORT), 0);	// wake up mode
}

/**
*	Destructor
*/
Motor::~Motor() {
	// Stop sending PWM
	mmio->RegisterWrite((szPWM_Base[m_nMotorID] + REG_ABORT), 1);	// Disable PWM signal
}

/**
 * Puts the motor into the neutral, angle 0 position by
 * calling the specific function Move(...).
 */
void Motor::Reset(void){
	// TO DO: Write code to reset motor to 0.0 degrees
	
	Move(0); 
}

/**
 * @return true when this motor is prepared to receive
 * a new SetSpeed or Move method call; otherwise false.
*/
bool Motor::IsReady(void)
{
	// TO DO: Write code below ...
int state = mmio -> RegisterRead((0xff200008));	
cout << state << "\n";
bool mask = static_cast<bool>(state & 1); 	
cout << mask<< "\n";
	return mask; // change as needed
}

/**
 *	Check the current motor angle
 */
float Motor::GetfAngle(void)
{
	// TO DO: Write code below ...
	
	
float fangle = mmio -> RegisterRead(szPWM_Base[m_nMotorID] + REG_HIGH_DUR);
fangle = (9*((fangle-25000)/5000)) -90; 
	return fangle; // change as needed
}

/**
 * Compute an appropriate delay value based on the given speed.
 * @param speed - a number between SPEED_MIN and SPEED_MAX,
 * Limit the angle to SPEED_MAX or SPEED_MIN if out of bounds
 * Compute motor_speed with your algorithm before writing to register
 */
void Motor::SetSpeed(int speed)
{
	// TO DO: Write code below ...
	
speed = min(speed,SPEED_MAX);
speed = max(speed,SPEED_MIN);
motor_speed = 1700 - (7*speed); 
mmio->RegisterWrite((szPWM_Base[m_nMotorID] + REG_ADJ_SPEED), motor_speed);

	
}

/**
 *	Return the current motor speed
 */
uint32_t Motor::GetSpeed(void)
{
	// TO DO: Write code below ...
	
	
int speed = mmio ->  RegisterRead(szPWM_Base[m_nMotorID] + REG_ADJ_SPEED);
speed = (1700 - speed)/7;

	return speed; // change as needed
}

/**
 *	Move motor to the specified angle. First...
 * @param fAngle - a number between DEGREE_MIN and DEGREE_MAX,
 *  Limit the angle to DEGREE_MAX or DEGREE_MIN if out of bounds
 *  If angle = -0.0 then set it to 0.0
 *  If controlling right side motors, set fAngle = -fAngle
 *  Compute PWM duty cycle with your algorithm before writing to register
 */
void Motor::Move(float fAngle) {

	// TO DO: Write code below ...
fAngle = min(fAngle,static_cast<float>(DEGREE_MAX));
fAngle = max(fAngle,static_cast<float>(DEGREE_MIN));
int duty_cycle = 25000 + 100000*((fAngle+90)/180); 
mmio->RegisterWrite((szPWM_Base[m_nMotorID] + REG_HIGH_DUR), duty_cycle);

 
}
