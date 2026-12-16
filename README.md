Embedded Design Final Project - Hexapod Walking & Sensing

Project Goals:
- Walking code, turning, moving backwards
- Sensing using one of: photoresistor, sonar, limit switch

## Light tracking on the DE10-Nano Spider

Use the Spider FPGA image with the four-channel ADC at `0x160`. Keep servo power off for the first test. From the repository root on the robot, run

```sh
cd servoControl
make
sudo ./spider --align-light --spider-adc-0x160 --dry-run
```

The dry run prints one decision and exits without initializing the legs or writing PWM registers. Calibrate with the lamp off, then aim at the left, back, front and right sensors in order. At the test prompt, put the lamp behind the robot and press Enter. Expect `Behind -> Right`.

### Manual movement

Run `sudo ./spider` for the manual menu. Verify both turn directions before using automatic tracking.

### Continuous tracking

Once the test area is clear and the robot is ready for movement, run

```sh
sudo ./spider --align-light --spider-adc-0x160
```

Calibrate once per run. The robot turns one cycle at a time and takes fresh readings after each turn. A rear reading starts a right turn. When centered or in darkness, the robot stands and keeps sensing. It resumes turning when the lamp moves to one side or behind it. Tracking never commands forward walking.

Press Ctrl+C to request shutdown. The current gait cycle may finish first. Missing fresh sensor data ends tracking with an error. Exiting disables servo PWM.

### Build notes

Both modes use the same executable. Plain `make` rebuilds it with the board's native `g++`. For an ARM cross-build, use `make CROSS_COMPILE=arm-linux-gnueabihf-`. Git tracks the old `spider` binary, so leave the rebuilt executable out of source commits.
