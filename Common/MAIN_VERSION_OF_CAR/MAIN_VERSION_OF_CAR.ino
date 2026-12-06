#include <Wire.h>
#include <LiquidCrystal.h>

#define Motor_return    0
#define Motor_forward     1
#define Motor_L_dir_pin  7
#define Motor_R_dir_pin  8
#define Motor_L_pwm_pin  9
#define Motor_R_pwm_pin  10
#define Joystick_Button_Pin 18
#define LEFT_ENCA 3
#define RIGHT_ENCA 2
#define CMPS14_address 0x60

 
const int rs = 37, en = 36, d4 = 35, d5 = 34, d6 = 33, d7 = 32;
LiquidCrystal lcd(rs, en, d4, d5, d6, d7); // LCD pin values 

// volatile for interrupts
volatile int counter = 0; // counter for amount of button presses
volatile unsigned long lastInterruptTime = 0; // millis() time of the last button interrupt
volatile unsigned long leftPulses = 0; // Encoder pulses on the left motor 
volatile unsigned long rightPulses = 0; // Encoder pulses on the right motor
volatile bool buttonPressed = false; // was the button pressed? yes/no

// constants
const int MIN_DRIVE_PWM = 60;
const unsigned long debounceDelay = 200;  // presses closer together than 200 ms are ignored (debounce)
const float leftPulsesPerCm = 13.53;     // encoder pulses per cm of travel (measured)
const float rightPulsesPerCm = 13.34;    // encoder pulses per cm of travel (measured)
const int headingTolerance = 2;  // turn is finished once the heading is within +-4 degrees of the target

// non constant variables
int mode = 0; // 0 = ESP/web mode, 1 = joystick drive mode
int xValue, yValue; // joysticks current x and y value around ~500 in the middle (on rest) for both
float xValuePercentage, yValuePercentage; // percentage of the x and y values
float heading = 0; //  current compass heading in degrees (0-359), corrected by headingOffset
float headingOffset = 0.0; // raw compass value that counts as north (set at startup or by Calibrate)
String headingCommand = ""; // command for turning
String driveCommand = ""; // command for driving
int driveSpeedPercent = 39; // base percentage for webpage


// Setup, we get the LCD Serial Wires and Pins setup
void setup() {
  lcd.begin(20,4);
  Serial.begin(9600);
  Wire.begin();
  if (readCompass()) {
    headingOffset = heading;
  }
  
  else {
    Serial.println("Face true north and reset"); // ERROR handling: compass not found at startup
  }
  pinMode(Motor_L_dir_pin, OUTPUT);
  pinMode(Motor_R_dir_pin, OUTPUT);
  pinMode(Motor_L_pwm_pin, OUTPUT);
  pinMode(Motor_R_pwm_pin, OUTPUT);
  pinMode(Joystick_Button_Pin, INPUT_PULLUP);
  pinMode(LEFT_ENCA, INPUT);
  pinMode(RIGHT_ENCA, INPUT);
  attachInterrupt(digitalPinToInterrupt(Joystick_Button_Pin), buttonInterrupt, FALLING);
  attachInterrupt(digitalPinToInterrupt(LEFT_ENCA), leftEncoderISR, RISING);
  attachInterrupt(digitalPinToInterrupt(RIGHT_ENCA), rightEncoderISR, RISING);
}


// Loop where we have all our main functions 
void loop() {
  readCompass(); 
  showHeading();
  showPulses();
  readValues();

  xValue = analogRead(A8);
  yValue = analogRead(A9);
  xValuePercentage = (xValue/1023.0) * 100;
  yValuePercentage = (yValue/1023.0) * 100;
  // If the button was pressed once then it switches to interface 2 then 1 etc
  if(counter % 2 == 0) {
    if (mode == 1) {
      analogWrite(Motor_L_pwm_pin, 0);
      analogWrite(Motor_R_pwm_pin, 0);
    }
    interface1();
  } else {
   interface2();
  }
  if(buttonPressed) {
    counter++;
    buttonPressed = false;
    while (Serial.available() > 0) Serial.read(); // clear leftover serial data after switching mode
  }
  // check if we're on drive mode
  if(mode == 1) 
  controlCar();

  delay(100);
}

//  Joystick button interrupt 
void buttonInterrupt() {
  unsigned long now = millis();
  if (now - lastInterruptTime > debounceDelay) {
    buttonPressed = true;
  }
  lastInterruptTime = now;
}

// left pulse counter
void leftEncoderISR() {
  leftPulses++;
}

// right pulse counter
void rightEncoderISR() {
  rightPulses++;
}

// Drive car mode function
void controlCar() {


  int x = map(xValue, 0, 1023, -255, 255); // map for speed 
  int y = map(yValue, 0, 1023, -255, 255);

  int leftMotor = y + x;
  int rightMotor = y - x;

  // mixing y and x can push a value past the PWM range 
  // so we clamp both motor speeds between -255 and 255
  leftMotor = constrain(leftMotor, -255, 255);
  rightMotor = constrain(rightMotor, -255, 255);

  // Left motor: sign of leftMotor = direction, its size = speed
  if (leftMotor >= 0) {
    digitalWrite(Motor_L_dir_pin, Motor_return); // positive (or zero): dir pin set to "return" "*! IMPORTANT one of the motors might be going backwards, probably the one in webpage line 271 probably fine to leave as is 
    analogWrite(Motor_L_pwm_pin, leftMotor); // PWM 0-255 speed
  } 
  else {
    digitalWrite(Motor_L_dir_pin, Motor_forward); // negative: opposite direction
    analogWrite(Motor_L_pwm_pin, -leftMotor); // PWM can't be negative, so we flip the sign
  }
  // Same logic as left motor
  if (rightMotor >= 0) {
    digitalWrite(Motor_R_dir_pin, Motor_return);
    analogWrite(Motor_R_pwm_pin, rightMotor);
  } 
  
  else {
    digitalWrite(Motor_R_dir_pin, Motor_forward);
    analogWrite(Motor_R_pwm_pin, -rightMotor);
  }

}

// Reads a command line from the webpage
// also runs the action
void readValues(){
  if (Serial.available() > 0){  // we only do something if a message is waiting
    String message = Serial.readStringUntil('\n');  // read up to the end of the line

    if (mode == 1) {                         // Drive mode: discard web commands
      Serial.print("Ignored (drive mode): ");
      Serial.println(message);
      return; 
    }

    Serial.print("Message received, content: ");  // debug echo
    Serial.println(message);  

    message.trim();

    // "Move:<distance>" -> drives car by given distance
    if (message.startsWith("Move:")) {
      driveCommand = message;
      interface1();
      moveCar(message.substring(5).toInt());
    }
    // "Speed:<1-100>" -> set drive speed as a percentage
    else if (message.startsWith("Speed:")){
      String value = message.substring(6);
      int percent = value.toInt();
      
      // Accept only 1-100
      // (value == String(percent) rejects things like "50abc")
      if(percent >= 1 && percent <= 100 && value == String(percent)){
        driveSpeedPercent = percent;
        driveCommand = message + "%";
        interface1();
        Serial.print("Drive speed set to ");
        Serial.println(driveSpeedPercent);
      }
      else{
        Serial.println("Enter number from 1 to 100"); // ERROR handling: invalid speed value
      }
    }
    // "Turn:<degrees>" -> turn relative to the current heading
    else if (message.startsWith("Turn:")) {
      int turnDegrees = message.substring(5).toInt();
      if (!readCompass()) {   // needs a fresh heading first
        Serial.println("Cannot turn: compass read failed."); // ERROR handling: compass read failed before turn
        return;
      }
      int target = ((int)round(heading) + turnDegrees) % 360;  // new absolute heading, 0-359
      if (target < 0) target += 360;   // % can give negatives 

      headingCommand = "deg:" + String(target);
      driveCommand = message;
      interface1();

      Serial.print("Turning to heading: ");
      Serial.println(target);
      find_heading(target); // rotate until compass gets the target 
    }
    // "Calibrate:North" -> treat the direction the car faces right now as north
    else if (message == "Calibrate:North") {
      if (readCompass()) {
        // Recover the raw bearing before replacing the existing offset.
        headingOffset += heading;
        if (headingOffset >= 360.0) headingOffset -= 360.0; // keep it between 0-360
        heading = 0.0;  // make it 0 (north)
        showHeading();
      } else {
        Serial.println("Cannot calibrate: compass read failed."); // ERROR handling
      }
    }
    // Any message containing "degree" -> handled by a diff function
    else if(message.indexOf("degree") > -1){
      Serial.println("Command = degree ");
      handleDegreeCommand(message);
    }
    else{
      Serial.println("Unknown command"); // ERROR handling: unknown command from ESP
    }
  }
}

// function to handle degree commands, rejects values outside 0-359
// refreshes LCD, finds the new targeted degree
void handleDegreeCommand(String message) {
  int pos = message.indexOf(':');
  if (pos == -1) return;
  

  int degree = message.substring(pos + 1).toInt();
  if (degree < 0 || degree >= 360) {
    Serial.println("Heading must be between 0 and 359 degrees.");  // ERROR handling: heading out of range
    return;
  }

  message.trim();
  headingCommand = message;
  headingCommand.replace("degree", "deg");
  switch (degree) {
    case 0:   driveCommand = "Find:North"; break;
    case 90:  driveCommand = "Find:East"; break;
    case 180: driveCommand = "Find:South"; break;
    case 270: driveCommand = "Find:West"; break;
    default:  driveCommand = message; break;
  }
  interface1();
  find_heading(degree);
}

// Moves the car a certain distance
void moveCar(int distanceCm) {
  if (distanceCm == 0) return;

  if (leftPulsesPerCm <= 0 || rightPulsesPerCm <= 0) { // *! this never really triggers but should be okay to leave as is 
    Serial.println("Enter both pulses-per-cm values first.");  // ERROR handling: encoder not calibrated
    return;
  }

  float distance = distanceCm; // the distance we get from a command 
  if (distance < 0) distance = -distance; 
  unsigned long leftTarget  = (unsigned long)(distance * leftPulsesPerCm + 0.5);  // pulses needed = cm × pulses-per-cm, +0.5 so the cast rounds instead of truncating (5 cm -> 68 pulses)
  unsigned long rightTarget = (unsigned long)(distance * rightPulsesPerCm + 0.5); // same logic as above
  if (leftTarget > 0) leftTarget--; // decrease by 1 because the car can coast a bit after the PWM is cut, so our earlier 68 pulses is 67 instead
  if (rightTarget > 0) rightTarget--;

  int direction = (distanceCm < 0) ? Motor_return : Motor_forward; // negative distance = reverse 
  digitalWrite(Motor_L_dir_pin, direction);
  digitalWrite(Motor_R_dir_pin, direction);

  noInterrupts(); 
  leftPulses = 0;
  rightPulses = 0;
  interrupts();

  // So in the webpage mode you can set the speed from 1-100, MIN_DRIVE_PWM is there because at less than 60 the motors are just not powerful enough
  // this is why we map it from 1-100% to 60-255
  int motorPwm = map(driveSpeedPercent, 1, 100, MIN_DRIVE_PWM, 255); 
  analogWrite(Motor_L_pwm_pin, max(MIN_DRIVE_PWM, motorPwm - 10));
  analogWrite(Motor_R_pwm_pin, motorPwm);

  bool leftRunning = true;
  bool rightRunning = true;
  unsigned long lastLeftCount = 0, lastRightCount = 0;
  unsigned long lastProgressTime = millis();
  const unsigned long STALL_TIMEOUT = 1000;   // ERROR handling 1000 ms with no new pulses = stalled

  // while either motor is running 
  // check pulses
  // check if we reached target 
  while (leftRunning || rightRunning) {
    unsigned long leftCount, rightCount;

    noInterrupts();
    leftCount = leftPulses;
    rightCount = rightPulses;
    interrupts();

    if (leftRunning && leftCount >= leftTarget) {
      analogWrite(Motor_L_pwm_pin, 0);
      leftRunning = false;
    }
    if (rightRunning && rightCount >= rightTarget) {
      analogWrite(Motor_R_pwm_pin, 0);
      rightRunning = false;
    }

    // Reset the stall timer whenever a running wheel makes progress
    if ((leftRunning && leftCount != lastLeftCount) ||
        (rightRunning && rightCount != lastRightCount)) {
      lastProgressTime = millis();
    }
    lastLeftCount = leftCount;
    lastRightCount = rightCount;

    // Safety stop: an encoder stopped reporting or a wheel is blocked
    if (millis() - lastProgressTime >= STALL_TIMEOUT) {
      analogWrite(Motor_L_pwm_pin, 0);
      analogWrite(Motor_R_pwm_pin, 0);
      Serial.println("Stopped: encoder stalled"); // ERROR handling: encoder stalled / wheel blocked
      break;
    }
  }

  showPulses();
}

// interface 1 for ESP Mode (sets mode to 0)
void interface1() {
    lcd.setCursor(0, 0);
    lcd.print("Mode: ESP     ");    // Shows that it's in ESP mode      
    lcd.setCursor(0, 1);                        
    lcd.print((headingCommand + "          ").substring(0, 10));
    lcd.setCursor(10, 1);
    lcd.print((driveCommand + "          ").substring(0, 10));
    mode = 0;
}

// interface 2 for Joystick mode (sets mode to 1)
void interface2() {
    lcd.setCursor(0, 0);
    lcd.print("Mode:Joystick");
    lcd.setCursor(0, 1);
    lcd.print("                    "); // clear the previous command or joystick values
    lcd.setCursor(0, 1);
    lcd.print("X:");
    lcd.print((int)xValuePercentage);
    lcd.print("%  Y:");
    lcd.print((int)yValuePercentage);
    lcd.print("%");
    mode = 1;
}

// Shows the counted pulses on the lcd screen 
void showPulses() {
  noInterrupts();
  unsigned long l = leftPulses;
  unsigned long r = rightPulses;
  interrupts();

  lcd.setCursor(0, 2);
  lcd.print("L:"); lcd.print(l); lcd.print("  ");
  lcd.print(l / leftPulsesPerCm, 1); lcd.print("cm     ");

  lcd.setCursor(0, 3);
  lcd.print("R:"); lcd.print(r); lcd.print("  ");
  lcd.print(r / rightPulsesPerCm, 1); lcd.print("cm     ");
}

// I2C compass degrees read  
bool readCompass() {
  Wire.beginTransmission(CMPS14_address); // begins talking to the CMPS14  
  Wire.write(0x01); // register 0x01 = 8-bit bearing (0-255)
  byte err = Wire.endTransmission(false); 

  if (err != 0) { // ERROR handling: can't talk to the CMPS14
    Serial.print("err: ");
    Serial.println(err);
    return false;
  }

  Wire.requestFrom((uint8_t)CMPS14_address, (uint8_t)1, (uint8_t)true);

  if (Wire.available()) {
    uint8_t bearing = Wire.read();
    heading = bearing * 360.0 / 256.0 - headingOffset; // convert 0-255 to degrees, then subtract the north offset
    if (heading < 0) {
      heading = heading + 360;
    }
    return true;
  }

  return false;
}

// "calculates" the direction the car is currently heading 
// 23-67 NE, 68-112 E, 113-157 SE, 158-202 S, 203-247 SW
// 248-292 W 293-337 NW 338-22 N
// heading can't be more than 360 or less than 0
void showHeading() {
  String direction;

  if (heading >= 23 && heading < 68) {
    direction = "NE";
  } else if (heading >= 68 && heading < 113) {
    direction = "E";
  } else if (heading >= 113 && heading < 158) {
    direction = "SE";
  } else if (heading >= 158 && heading < 203) {
    direction = "S";
  } else if (heading >= 203 && heading < 248) {
    direction = "SW";
  } else if (heading >= 248 && heading < 293) {
    direction = "W";
  } else if (heading >= 293 && heading < 338) {
    direction = "NW";
  } else {
    direction = "N";
  }

  lcd.setCursor(14, 0);
  lcd.print("      ");
  lcd.setCursor(14, 0);
  lcd.print((int)heading);
  lcd.print(" ");
  lcd.print(direction);
}

// Moves the car left or right
// depending on what degree it needs to turn to
void find_heading(int given_degree) {
  if (driveCommand == "failure") { // ERROR handling: clear an old "failure" message from the LCD before a new turn
    driveCommand = "";             // ERROR handling: remove the failure text
    interface1();                  // ERROR handling: redraw the LCD without it
  }
  // ERROR handling, we start counting the time from start till possible failure/success
  unsigned long startTime = millis(); // ERROR handling: time the turn started, used for escalation
  bool turnFailed = false;            // ERROR handling: set to true if the turn times out
  bool lastClockwise = false;         // ERROR handling: remembers the original direction so we can try the opposite one

  while (!buttonPressed) {
    if (!readCompass()) {
      Serial.println("Compass read failed"); // ERROR handling
      break;
    }

    showHeading(); // direction it's facing

    float error = given_degree - heading; // shortest-turn error: -180..180, positive = turn clockwise
    if (error > 180) error -= 360;
    if (error < -180) error += 360;

    if (abs(error) <= headingTolerance) break;

    unsigned long turnElapsed = millis() - startTime; // ERROR handling: how long we've been trying to turn
    bool clockwise = error > 0;
    int speed = 90;

    // ERROR handling: Escalate if the target heading has not been reached.
    // Escalation: <5 s speed 100, 5-10 s full speed, 10-15 s full speed in the opposite direction, 15 s+ give up (failure)
    if (turnElapsed >= 15000) {               // ERROR handling: 15 s+ -> stop trying
      turnFailed = true;                      // ERROR handling: mark the turn as failed
      break;                                  // ERROR handling: leave the turning loop
    } else if (turnElapsed >= 10000) {        // ERROR handling: 10-15 s -> try the other way
      clockwise = !lastClockwise;             // ERROR handling: reverse the original direction
      speed = 255;                            // ERROR handling: full speed
    } else {                                  // ERROR handling: under 10 s -> normal turn
      lastClockwise = clockwise;              // ERROR handling: save the direction for the reverse step
      if (turnElapsed >= 5000) speed = 255;   // ERROR handling: 5-10 s -> try harder (full speed)
    }
    // clockwise: left wheel forward, right wheel back (spin in place)
    digitalWrite(Motor_L_dir_pin, clockwise ? Motor_forward : Motor_return);
    digitalWrite(Motor_R_dir_pin, clockwise ? Motor_return : Motor_forward);
    analogWrite(Motor_L_pwm_pin, speed);
    analogWrite(Motor_R_pwm_pin, speed);

    delay(10);
  }

  analogWrite(Motor_L_pwm_pin, 0);
  analogWrite(Motor_R_pwm_pin, 0);

  if (turnFailed) {
    driveCommand = "failure"; // ERROR handling
    interface1();             // ERROR handling
  }
}

