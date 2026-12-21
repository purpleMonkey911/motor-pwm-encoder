# motor-pwm-encoder

## Overview
motor-pwm-encoder is a bare metal STM32G4 application that will show use of the following:
- motor control via PWM
- motor control feedback via 2-phase encoder
- button implementation via GPIO

For tbis example, we are using a Capacitive Touch sensor for a button.

This example simulates a motorized drawer.
Operation control is as follows:
- When power is applied, the drawer will home the motor to find the open and close positions (not cpatured in the video below)
- Handle button operations to toggle drawer in open and close positions

![motor-pwm-encoder](./doc/motor-pwm-encoder.jpg)

[Here](https://youtu.be/UW3igkcbUjs?si=Tv5RwpfHBcv8bQST) is a video of the Drawer simulation

## Hardware
- STM32G474 board (e.g. Nucleo board)
- [Gobilda 5203 servo motor](https://www.gobilda.com/5203-series-yellow-jacket-planetary-gear-motor-3-7-1-ratio-1620-rpm-3-3-5v-encoder/)
- [Gobilda 1x20A motor controller](https://www.gobilda.com/1x20a-motor-controller/)
- button ([Capacitive Touch sensor TTT223](https://www.amazon.com/DEVMO-Digital-Capacitive-Arduino-TTP223B/dp/B07R45CPNN))
- FTDI LC231x UART-to-USB bridge (debug UART) (optional)

| Sensor                         |  STM32G4 GPIO  | Nucleo pin  | Notes
| ------------------------------ |  ------------- | ----------- | ----- 
| motor controller PWM control   |  PA10          | CN10 pin 33 | PWM output (50Hz)
| motor controller PWM GND       |  N/A           | CN10 pin 20 | GND
| 5203 encoder chanA             |  PB6           | CN10 pin 17 | Encoder ChA
| 5203 encoder chanB             |  PB7           | CN7 pin 21  | Encoder ChB
| 5203 encoder Vcc               |  N/A           | CN7 pin 16  | 3.3V reference for encoder
| 5203 encoder GND               |  N/A           | CN7 pin 20  | GND reference for encoder
| Button GND                     |  N/A           | CN7 pin 22  | GND reference for button
| Button reference               |  PC2           | CN7 pin 35  | 3.3V reference for button
| Button input                   |  PC3           | CN7 pin 37  | Button input
| FTDI LC231x Rx                 |  PC5           | CN10 pin 35 | LC231x Rx <-> STM32 UART Tx
| FTDI LC231x Tx                 |  PC4           | CN10 pin 37 | LC231x Tx <-> STM32 UART Rx

## Build
### Build locally
This software can be built locally using the make utility

`make`

The output files will be in the `./build` folder

## Output
### Binary files
* `motor-pwm-encoder.bDRAWER_DEBUG_UART_GPIO_PIN_TXin`- binary image loaded with STM32 programming tools
* `motor-pwm-encoder.elf` - binary image containing application and symbols used in debug environment

### Other files
* `motor-pwm-encoder.list` - disassembly listing
* `motor-pwm-encoder.map` - memory map file

## Flashing
This application is flashed onto the board via JTAG.  Therefore, the following are required:
- ST-Link debugger/programmer
- STM32 Programmer software (e.g. STM32CubeProgrammer)

## References
- [Gobilda 5203 servo motor](https://www.gobilda.com/5203-series-yellow-jacket-planetary-gear-motor-3-7-1-ratio-1620-rpm-3-3-5v-encoder/) [datasheet](https://www.gobilda.com/content/spec_sheets/5203-2402-0003_spec_sheet.pdf)
- [Gobilda 1x20A motor controller](https://www.gobilda.com/1x20a-motor-controller/)
