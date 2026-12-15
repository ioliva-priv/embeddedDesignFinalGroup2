Embedded Design Final Project - Hexapod Walking & Sensing

Project Goals:
- Walking code, turning, moving backwards
- Sensing using one of: photoresistor, sonar, limit switch


## Light alignment (DE10-Nano Spider)

On the robot's Linux terminal, from the repo root:

```sh
cd servoControl
make align CROSS_COMPILE=
sudo ./spider-align --align-light --spider-adc-0x160 --dry-run
```

Use the Spider FPGA image with the four-channel ADC at `0x160`. Keep servo power off for the dry run. Follow the lamp-off, left, back, front, and right calibration prompts, then put the lamp behind the robot. `Behind -> Right` is the expected output. Dry run does not initialize the legs or write to the PWM registers.

Once the manual turn directions have been verified on this robot and the area is clear, rerun without `--dry-run` to enable movement. The robot turns one gait cycle, takes fresh readings, and stops when the lamp is centered or lost, readings fail, or six turns are reached. It does not walk forward. Calibration is repeated each run. Running `./spider-align` without arguments keeps the manual movement menu.
