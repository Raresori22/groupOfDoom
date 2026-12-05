#include <Wire.h>
#include <LiquidCrystal.h>

#define Motor_return    0
#define Motor_forward     1
#define Motor_L_dir_pin  7
#define Motor_R_dir_pin  8
#define Motor_L_pwm_pin  9
#define Motor_R_pwm_pin  10
#define LEFT_ENCA 3
#define RIGHT_ENCA 2
#define CMPS14_address 0x60


const int rs = 37, en = 36, d4 = 35, d5 = 34, d6 = 33, d7 = 32;
LiquidCrystal lcd(rs, en, d4, d5, d6, d7);

volatile int counter = 0;
volatile unsigned long lastInterruptTime = 0;
volatile bool buttonPressed = false;
volatile unsigned long leftPulses = 0;
volatile unsigned long rightPulses = 0;
const int MIN_DRIVE_PWM = 60;
const unsigned long debounceDelay = 200;
const float leftPulsesPerCm = 13.53;     // Enter your measured value
const float rightPulsesPerCm = 13.34;    // Enter your measured value

int mode = 0;
int xValue, yValue;
float xValuePercentage, yValuePercentage;
int joystickButtonPin = 18;

const int headingTolerance = 4;
const float HEADING_KP = 3.0;
const int turnAngle = 110;
float heading = 0;
float headingOffset = 0.0;
String headingCommand = "";
String driveCommand = "";
int driveSpeedPercent = 39;

void setup() {
  lcd.begin(20,4);
  Serial.begin(9600);
  Wire.begin();
  if (readCompass()) {
    headingOffset = heading;
  }
  
  else {
    Serial.println("Face true north and reset"); // ERROR: compass not found at startup
  }
  pinMode(Motor_L_dir_pin, OUTPUT);
  pinMode(Motor_R_dir_pin, OUTPUT);
  pinMode(Motor_L_pwm_pin, OUTPUT);
  pinMode(Motor_R_pwm_pin, OUTPUT);
  pinMode(joystickButtonPin, INPUT_PULLUP);
  pinMode(LEFT_ENCA, INPUT);
  pinMode(RIGHT_ENCA, INPUT);
  attachInterrupt(digitalPinToInterrupt(joystickButtonPin), buttonInterrupt, FALLING);
  attachInterrupt(digitalPinToInterrupt(LEFT_ENCA), leftEncoderISR, RISING);
  attachInterrupt(digitalPinToInterrupt(RIGHT_ENCA), rightEncoderISR, RISING);
}

void loop() {
  readCompass();
  showHeading();
  showPulses();
  readValues();

  xValue = analogRead(A8);
  yValue = analogRead(A9);
  xValuePercentage = (xValue/1023.0) * 100;
  yValuePercentage = (yValue/1023.0) * 100;

  if(counter % 2 == 0) {
    interface1();
  } else {
   interface2();
  }
  if(buttonPressed) {
    counter++;
    buttonPressed = false;
    while (Serial.available() > 0) Serial.read();
  }
  if(mode == 1) 
  controlCar();

  delay(100);
}

void buttonInterrupt() {
  unsigned long now = millis();
  if (now - lastInterruptTime > debounceDelay) {
    buttonPressed = true;
  }
  lastInterruptTime = now;
}


void leftEncoderISR() {
  leftPulses++;
}

void rightEncoderISR() {
  rightPulses++;
}

void controlCar() {


  int x = map(xValue, 0, 1023, -255, 255);
  int y = map(yValue, 0, 1023, -255, 255);

  int leftMotor = y + x;
  int rightMotor = y - x;

  leftMotor = constrain(leftMotor, -255, 255);
  rightMotor = constrain(rightMotor, -255, 255);


  if (leftMotor >= 0) {
    digitalWrite(Motor_L_dir_pin, Motor_return);
    analogWrite(Motor_L_pwm_pin, leftMotor);
  } 
  else {
    digitalWrite(Motor_L_dir_pin, Motor_forward);
    analogWrite(Motor_L_pwm_pin, -leftMotor);
  }

  if (rightMotor >= 0) {
    digitalWrite(Motor_R_dir_pin, Motor_return);
    analogWrite(Motor_R_pwm_pin, rightMotor);
  } 
  
  else {
    digitalWrite(Motor_R_dir_pin, Motor_forward);
    analogWrite(Motor_R_pwm_pin, -rightMotor);
  }

}

void readValues(){
  if (Serial.available() > 0){
    String message = Serial.readStringUntil('\n');

    if (mode == 1) {                         // Drive mode: discard web commands
      Serial.print("Ignored (drive mode): ");
      Serial.println(message);
      return;
    }

    Serial.print("Message received, content: ");
    Serial.println(message);

    message.trim();
    if (message.startsWith("Move:")) {
      driveCommand = message;
      interface1();
      moveCar(message.substring(5).toInt());
    }
    else if (message.startsWith("Speed:")){
      String value = message.substring(6);
      int percent = value.toInt();

      if(percent >= 1 && percent <= 100 && value == String(percent)){
        driveSpeedPercent = percent;
        driveCommand = message + "%";
        interface1();
        Serial.print("Drive speed set to ");
        Serial.println(driveSpeedPercent);
      }
      else{
        Serial.println("Enter number from 1 to 100"); // ERROR: invalid speed value
      }
    }
    else if (message.startsWith("Turn:")) {
      int turnDegrees = message.substring(5).toInt();
      if (!readCompass()) {
        Serial.println("Cannot turn: compass read failed."); // ERROR: compass read failed before turn
        return;
      }
      int target = ((int)heading + turnDegrees) % 360;
      if (target < 0) target += 360;

      headingCommand = "deg:" + String(target);
      interface1();

      Serial.print("Turning to heading: ");
      Serial.println(target);
      find_heading(target);
    }
    else if (message == "Calibrate:North") {
      if (readCompass()) {
        // Recover the raw bearing before replacing the existing offset.
        headingOffset += heading;
        if (headingOffset >= 360.0) headingOffset -= 360.0;
        heading = 0.0;
        showHeading();
      } else {
        Serial.println("Cannot calibrate: compass read failed."); // ERROR handling
      }
    }
    else if (message == "find:North") {
      find_heading(0);
    }
    else if (message.indexOf("LCD") > -1){
      Serial.println("Command = LCD ");
      int pos_s = message.indexOf(":");
      if (pos_s > -1){
        String stat = message.substring(pos_s + 1);
        lcd.setCursor(0,0);
        lcd.print(stat);
      }
    }
    else if(message.indexOf("dist") > -1){
      Serial.println("Command = dist ");
      int pos_s = message.indexOf(":");
      if (pos_s > -1){
        driveCommand = message;
        interface1();
        int distance = message.substring(pos_s + 1).toInt();
        moveCar(distance);
      }
    }
    else if(message.indexOf("degree") > -1){
      Serial.println("Command = degree ");
      handleDegreeCommand(message);
    }
    else{
      Serial.println("Unknown command"); // ERROR: unknown command from ESP
    }
  }
}

void handleDegreeCommand(String message) {
  int pos = message.indexOf(':');
  if (pos == -1) return;
  

  int degree = message.substring(pos + 1).toInt();
  if (degree < 0 || degree >= 360) {
    Serial.println("Heading must be between 0 and 359 degrees.");  // ERROR: heading out of range
    return;
  }

  message.trim();
  headingCommand = message;
  headingCommand.replace("degree", "deg");
  interface1();
  find_heading(degree);
}

void moveCar(int distanceCm) {
  if (distanceCm == 0) return;

  if (leftPulsesPerCm <= 0 || rightPulsesPerCm <= 0) {
    Serial.println("Enter both pulses-per-cm values first.");  // ERROR: encoder not calibrated
    return;
  }

  float distance = distanceCm;
  if (distance < 0) distance = -distance;
  unsigned long leftTarget  = (unsigned long)(distance * leftPulsesPerCm + 0.5);
  unsigned long rightTarget = (unsigned long)(distance * rightPulsesPerCm + 0.5);
  if (leftTarget > 0) leftTarget--;
  if (rightTarget > 0) rightTarget--;

  int direction = (distanceCm < 0) ? Motor_return : Motor_forward;
  digitalWrite(Motor_L_dir_pin, direction);
  digitalWrite(Motor_R_dir_pin, direction);

  noInterrupts();
  leftPulses = 0;
  rightPulses = 0;
  interrupts();

  int motorPwm = map(driveSpeedPercent, 1, 100, MIN_DRIVE_PWM, 255);
  analogWrite(Motor_L_pwm_pin, max(MIN_DRIVE_PWM, motorPwm - 10));
  analogWrite(Motor_R_pwm_pin, motorPwm);

  bool leftRunning = true;
  bool rightRunning = true;
  unsigned long lastLeftCount = 0, lastRightCount = 0;
  unsigned long lastProgressTime = millis();
  const unsigned long STALL_TIMEOUT = 1000;   // ms with no new pulses = stalled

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
      Serial.println("Stopped: encoder stalled"); // ERROR: encoder stalled / wheel blocked
      break;
    }
  }

  noInterrupts();
  unsigned long finalLeft = leftPulses;
  unsigned long finalRight = rightPulses;
  interrupts();

  showPulses();
}


void interface1() {
    lcd.setCursor(0, 0);
    lcd.print("Mode: ESP     ");          
    lcd.setCursor(0, 1);                        
    lcd.print(headingCommand.substring(0, 10)); 
    lcd.print("    ");                          
    lcd.print((driveCommand + "          ").substring(0, 10));
    mode = 0;
}

void interface2() {
    lcd.setCursor(0, 0);
    lcd.print("Mode: Joystick");
    lcd.setCursor(0, 1);
    char joystickRow[21];
    snprintf(joystickRow, sizeof(joystickRow), "X:%3d%%    Y:%3d%%    ",
             (int)xValuePercentage, (int)yValuePercentage);
    lcd.print(joystickRow);
    mode = 1;
}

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

bool readCompass() {
  Wire.beginTransmission(CMPS14_address);
  Wire.write(0x01);
  byte err = Wire.endTransmission(false);

  if (err != 0) {
    Serial.print("err: ");
    Serial.println(err);
    return false;
  }

  Wire.requestFrom((uint8_t)CMPS14_address, (uint8_t)1, (uint8_t)true);

  if (Wire.available()) {
    uint8_t bearing = Wire.read();
    heading = bearing * 360.0 / 256.0 - headingOffset;
    if (heading < 0) {
      heading = heading + 360;
    }
    return true;
  }

  return false;
}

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

  /*Serial.print(heading);
  Serial.print(" ");
  Serial.println(direction);*/

  lcd.setCursor(14, 0);
  lcd.print("      ");
  lcd.setCursor(14, 0);
  lcd.print((int)heading);
  lcd.print(" ");
  lcd.print(direction);
}

void find_heading(int given_degree) {
  if (driveCommand == "failure") {
    driveCommand = "";
    interface1();
  }

  unsigned long startTime = millis();
  bool turnFailed = false;
  bool lastClockwise = false;

  while (true) {
    if (!readCompass()) {
      Serial.println("Compass read failed"); // ERROR handling
      break;
    }

    showHeading();

    float error = given_degree - heading;
    if (error > 180) error -= 360;
    if (error < -180) error += 360;

    if (abs(error) <= headingTolerance) break;

    unsigned long turnElapsed = millis() - startTime;
    bool clockwise = error > 0;
    int speed = 100;

    // ERROR handling: Escalate if the target heading has not been reached.
    if (turnElapsed >= 15000) {
      turnFailed = true;
      break;
    } else if (turnElapsed >= 10000) {
      clockwise = !lastClockwise;
      speed = 255;
    } else {
      lastClockwise = clockwise;
      if (turnElapsed >= 5000) speed = 255;
    }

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

