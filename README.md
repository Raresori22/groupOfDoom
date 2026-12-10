# groupOfDoom – Wi-Fi-Controlled Robot Car

Team project for the Embedded Systems Project Work course at Tampere University of Applied Sciences (TAMK).

An Arduino Mega robot car that can be driven with a joystick or controlled from a web page served by an ESP8266 over Wi-Fi. It drives exact distances using wheel encoders and turns to a compass heading using an I2C compass.

## Pictures

![Robot car on a lab bench next to a laptop showing the web controls](images/IMG_7083.jpg)

*The lab setup with the ESP8266 web interface open on the laptop. The page lets the operator set the speed, drive forward or backward by 10 or 50 cm, and turn to a compass heading.*

![Overhead view of the robot car, Arduino Mega, ESP8266, joystick, and LCD](images/IMG_7085.jpg)

*A close-up of the prototype wiring. The LCD shows ESP mode, a heading of 196° (south), and measured wheel travel of 10.2 cm on the left and 10.1 cm on the right for a 10 cm reverse command.*

## Features

- **Two control modes**, switched with the joystick button: Joystick mode and ESP (web) mode
- **Joystick driving**: stick position controls direction and speed
- **Web control page** (hosted on the ESP8266): drive 10 cm / 50 cm forward or backward, turn by a set angle, find North / East / South / West, recalibrate North, set the driving speed
- **Encoder-based distance driving**: wheel encoders counted with hardware interrupts, calibrated separately for each wheel (pulses per cm)
- **Compass navigation**: CMPS14 compass over I2C, heading offset calibrated at startup, proportional turning within a few degrees of the target
- **Safety stops**: the car stops if a wheel stalls (no encoder pulses), if a turn times out, or if the compass cannot be read
- **20x4 LCD** showing the current mode, heading, compass direction and distance driven by each wheel
- **Input validation**: invalid speed or heading commands are rejected with an error message

## Hardware

- Arduino Mega 2560
- ESP8266 Wi-Fi module
- Two DC motors with encoders and a motor driver
- CMPS14 compass module (I2C)
- Analog joystick with push button
- 20x4 character LCD

## How it works

The browser sends requests to the web server on the ESP8266 (for example `/forwards10` or `/find-north`). The ESP8266 turns each request into a text command and sends it to the Arduino Mega over UART serial:

| Command | Effect |
|---|---|
| `Move:<cm>` | Drive forward (positive) or backward (negative) the given distance |
| `Speed:<1-100>` | Set the driving speed in percent |
| `Turn:<degrees>` | Turn by the given angle |
| `degree:<0-359>` | Turn to an absolute compass heading |
| `Calibrate:North` | Treat the direction the car faces right now as North |

The Arduino parses the command, runs it using the encoders or the compass, and shows the result on the LCD. Commands are ignored while the car is in Joystick mode.

## Repository structure

```
Car/
  Final/
    Car_Main/              Final Arduino Mega code for the car
    ESP_Web_Control/       ESP8266 web server; data/ holds the web page (HTML, CSS, JS)
  Previous_versions/
    1_Button_Drive/        First version: drive forward and backward with a button
    2_Joystick_Drive/      Joystick driving
    3_Encoders_Compass/    Encoder distance driving and compass reading over I2C
    4_Serial_Commands/     Parsing text commands from serial and showing them on the LCD
MQTT/                      Course exercises sending sensor data to an MQTT broker over Ethernet
Exercises/                 Basic course exercises: LEDs, buttons, LCD, interrupts, light sensor
docs/                      Final demo checklist and presentation guidelines
images/                    Photos of the car
```

## Running it

1. Open `Car/Final/Car_Main/Car_Main.ino` in the Arduino IDE and upload it to the Arduino Mega.
2. Install the ESP8266 board package, open `Car/Final/ESP_Web_Control/ESP_Web_Control.ino`, set your Wi-Fi network name and password, and upload it to the ESP8266.
3. Upload the `data/` folder to the ESP8266 file system (SPIFFS) using the [ESP8266 filesystem uploader plugin](https://github.com/esp8266/arduino-esp8266fs-plugin).
4. Start the car facing North (the compass offset is set at startup, or use the calibrate button on the page later), open the IP address printed by the ESP8266 in a browser, and switch the car to ESP mode with the joystick button.
