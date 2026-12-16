# Final Project
## Light-Controlled Spider Robot 

### Yuri Platonoff, Miles Zuercher, Ian Oliva, John Nolan
#### platonoffy21@gmail.com, mileszuercher@gmail.com, oliva.ia@northeastern.edu, nolan.jo@northeastern.edu

#### Submit date: 12/16/2026
#### Due Date: 12/16/2026

**Abstract**

The purpose of this project was to develop an autonomous light-tracking system using the Terasic Spider hexapod robot with a DE10-Nano FPGA development board. Four photoresistors were mounted on the spider to detect variations in light intensity from different directions. These analog signals were converted into digital values using the onboard analog-to-digital (ADC) and accessed through memory-mapped registers using C++. To account for differences in sensor sensitivity and fluctuations in ambient lighting, a calibration procedure and moving-average filter were implemented. The processed sensor readings were then used to determine the direction of the light source and control the spider’s movement through a modified tripod gait. A continuous feedback loop allowed the spider to reassess its orientation after each turning cycle and respond to changes in the position of the light source. THis project demonstrates the integration of analog sensors, FPGA-based hardware interfaces, and embedded software to produce an autonomous robotic control system.

**1	Introduction**

The goal of this project was to program a Terasic spider robot to walk in all directions, and have it move autonomously by integrating 4 photoresistors onto the spider's DE0-Nano Altera FPGA board as inputs,driving the direction of the spider's movement. This involved Memory mapping the spider's FPGA interface to the DE0-Nano-SoC processor’s memory space, and writing C++ code to connect the movement state to the photo resistors sensor values. 

![Figure 1](images/image1.png)

**2	Modifications to Spider**

**2.1	Implementation of Walk Cycle**

The Terasic Spider is a hexapod, with each leg being comprised of three servos, a “hip” which rotates the entire leg forwards or backwards, a “knee” which lifts or lowers the leg, and an “ankle” which changes the angle at which the leg contacts the ground. In the basic implementation of the walk cycle, the ankle is unused, and the rest of this report will instead focus on maneuvering using the hips and knees of each leg. 	

The traditional hexapod walk cycle consists of four “frames,” each of which involves a key collection of movements which, when conducted in sequence, walks the spider forwards one step at a time. Similarly to how a typical quadruped walk cycle involves lifting two opposite legs at a time, the hexapod walk cycle involves lifting and moving three “opposing” legs. This is called a tripod gait. The hexapod is thus split into two tripods: the first tripod includes the front right, back right, and middle left legs (this will be referred to as “tripod 1”), and the second tripod includes the front left, back left, and middle right legs (this will be referred to as “tripod 2”). This configuration is visualized below in Figure 1.

![Figure 2](images/image2.png)

Figure 1. The spider’s two tripods (with an arrow signifying the forward direction). Tripod 1 is red, and tripod 2 is blue.

Starting from the default position (all legs down, hips neutral), frame 0 involves grounding tripod 2 (which, in this case, is already grounded) by setting its legs’ knees’ angles to 0 and then tripod 1’s knees after tripod 2 stops moving. Frame 1 rotates the hips of the raised tripod 1 forwards and the hips of the grounded tripod 2 backwards simultaneously. Frames 2 and 3 are the inverse of frame 0, with frame 2 lowering tripod 1 and subsequently raising tripod 2. In frame 3, tripod 2 is swiveled back by the hips, and tripod 1 swivels forwards. An additional frame 4 exists to reset the spider to its default state, and is not used in the walk cycle, which only involves cycling between frames 0-3.

To modify this system to move in non-forward directions, specific motor movements are inverted based on the desired type of movement. To move backwards, every movement in frames 1 and 3 (rotating of the hips) is inverted, meaning that every grounded leg shifts forwards while every raised leg shifts backwards. To turn right, every hip movement on the right side of the spider is inverted, as if the spider is moving backwards, but the left side’s hip movements are instead left unchanged. This causes the left side of the hexapod to walk forwards while the right side walks backwards, making the spider spin clockwise. This process is inverted to make the spider spin counterclockwise. The C++ code implementing each of these movement frames is attached in Appendix 5.1.

**2.2	Addition of Photoresistors**

The goal of this project was to get the spider to walk towards a shining light, which requires a prerequisite of sensing light in multiple directions. In order to achieve this, the spider was outfitted with four photoresistors, one pointing in each direction. When completely covered, the photoresistor’s resistance neared infinity. With a phone flashlight shining directly on the photoresistor, its resistance dropped to approximately 100Ω. Each photoresistor was then connected on one end to the DE10-SoC’s ADC’s 3.3V DC voltage source, and on the other end in series with two 22kΩ resistors in parallel acting as an 11kΩ pulldown resistor to ground, forming a voltage divider. 

![Figure 3](images/image3.png)

Figure 2. A diagram of one photoresistor module connected to the spider.

Voltage was then read between each photoresistor and its respective 11kΩ equivalent resistance and connected to the onboard ADC. When the photoresistor is not exposed to any light, its resistance approaches infinity and the voltage read by the ADC approaches zero. When the photoresistor is exposed to the max amount of light, its resistance approaches zero and the voltage read by the ADC approaches 3.3V.

Each of the photoresistor circuit modules was then mounted onto a breadboard on the acrylic top of the spider, directly above the DE10-SoC. Right now, the breadboard stays on the spider without issue throughout the cycle of typical use (because the cables to the power source and the cables to the ADC are on opposite sides of the breadboard, the breadboard almost straps itself in automatically without any other fastening). On the other hand, if the spider robot were to be assembled more permanently, the adhesive on the bottom of the breadboard could be attached to the top of the spider.

Once mounted, the photoresistor modules were tested by printing the individual ADC outputs into the console using the C++ program described below in section 2.3.

**2.3	Photoresistor Interface with Spider DE10-SoC**

The C++ program maps the FPGA peripherals into the Linux process through /dev/mem. The lightweight processor-to-FPGA bridge has a base address of 0xFF200000. The ADC starts at offset 0x160, with four bytes between successive channel registers.

The existing analog-to-digital converter (ADC) interface on the DE10-Nano was used to acquire the analog voltage signals generated by the four photoresistor circuits. Since each sensor produced an analog voltage compatible with the ADC inputs, no additional custom FPGA logic was required for sensor processing. The ADC measurements were accessed through memory-mapped registers, with filtering, calibration, and directional decision-making performed in software using C++. 

![Figure 4](images/image4.png)

Writing 1 to offset 0x164 enables automatic updates. Reading the same offset returns CH1. In each 32-bit register, bit 15 flags a fresh measurement and bits 0–11 hold the ADC value from 0 to 4095. The program accepts a sample only when all four channels are fresh. 

For calibration, we averaged 15 complete samples with the lamp off, then 15 at each of four direct lamp positions. We kept the lamp at a consistent distance and used each sensor’s own direct reading. Calibration requires a rise of at least 100 ADC counts above ambient on every channel. During tracking, each decision uses three new samples per channel. 

During testing under typical room lighting conditions, the raw ADC measurements ranged from approximately 500 to 1000. When a flashlight was directed towards an individual photoresistor, the corresponding ADC measurement increased to approximately 2000–3300. These measurements demonstrated a distinguishable difference between ambient and direct illumination. To account for differences in individual sensor sensitivity, the final implementation normalized these measurements using the calibration references. A minimum normalized light intensity of 0.15 was then used to distinguish the presence of a light source from ambient lighting conditions.

**2.4	Walk Cycle Modifications to React to External Stimuli**

The controller subtracts right from left to obtain the lateral difference L and rear from front to obtain F. If the brightest calibrated reading is below 0.15, the robot stands. Otherwise, the controller compares L with a tolerance D. It turns left when L exceeds D and right when L is below -D. If neither side wins and F is below −0.08, the lamp is classified as behind and the robot turns right once. In all other cases, it stands and continues sensing. 

We added hysteresis so a small change in the side readings after a turn is less likely to trigger an immediate reversal. When the front reading exceeds the rear reading and the robot would start or reverse a turn, D is the larger of 0.15 and 0.50 × F. Otherwise, D is the larger of 0.08 and 0.27 × |F|. These values describe sensor differences and do not establish a physical angle. 

After one turn, the program collects a fresh set of readings. When it changes from turning to standing, it commands frame 4 once. It continues monitoring until the operator interrupts it or the program cannot obtain enough fresh samples. 

**3	Results**

We compared the direction printed by the controller with the direction the robot actually turned. During one lab test, a light on the right produced a right-turn message, but the Spider turned left. A rear light produced the same motion. Both inputs call the same turn routine, so a single direction error could affect both cases. We exchanged the left and right hip multipliers during testing. The final physical direction of each command still needs confirmation. 

We also observed that a complete turning cycle could carry the robot past the lamp. The next sensor reading then requested a turn in the opposite direction. With a stationary lamp, the robot could alternate between left and right turns instead of settling. This observation motivated the change to the steering thresholds described in Section 2.4. 

We tested the revised controller using simulated sensor readings and recorded the commands sent to the simulated motor registers. For example, with a front-to-rear difference of 1.00, a side difference of 0.35 exceeded the original threshold of 0.27. Following a change in direction, the revised threshold was 0.50. The robot therefore held its stance in the simulation until the side difference became large enough to request a new turn. 

![Figure 5](images/image5.png)

During startup, several joints occasionally shook or appeared weak. The automatic mode initially created two sets of motor objects, so we revised it to initialize the motors once. Jitter also occurred during manual operation, where initialization already occurred once. The cause of the startup issue remains unresolved. 

**4	Conclusion**

The goal of building a walking autonomous spider, whose movement was dictated by photoresistor inputs was a success, with the calibration of the photo resistor inputs, a moving average of their values, and a light difference constant making for a quite reliable movement system.This project helped develop skills in memory mapping FPGA, C++ for robotics, and integrating analog sensors to FPGA. 

A longer approach was taken, writing the spider movement code from scratch, which gave the benefit of modularity of the movement. Implementing other walking gaits, to optimize for speed and efficiency, would be an easy next improvement. Additionally, adding other kinds of sensors to increase the complexity of the spider's actions would be an interesting addition.
