#include <LiquidCrystal.h>
#include <SoftwareSerial.h>

// =========================
// LCD SETUP
// =========================
LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

// =========================
// BLUETOOTH (HC-05)
// =========================
// HC-05 TX -> A0  (Arduino RX)
// HC-05 RX -> D10 (Arduino TX, via 2k/1k divider)
SoftwareSerial BT(A3, A2);  // RX, TX

// false = auto line-follow; true = manual BT control
bool manualMode = false;

// =========================
// GROUP / TASK PARAMETERS
// =========================
const int GROUP_NUMBER      = 1;    // <-- change to your group
const int X0_CM             = 50;   // distance at which timed stop begins
const unsigned long STOP_DURATION_MS = 5000;  // stop duration in ms (5 seconds)

// =========================
// MOTOR & SENSOR PINS
// =========================
// Motor driver pins (L298N or similar)
const int IN1 = 19;   // Motor 1 IN1 (A5 as digital 19)
const int IN2 = 2;    // Motor 1 IN2
const int IN3 = 12;   // Motor 2 IN3
const int IN4 = 13;   // Motor 2 IN4

const int ENA = 3;    // PWM pin for Motor 1
const int ENB = 11;   // PWM pin for Motor 2

// IR line sensors
/*const int IR1 = A3;   // Right sensor
const int IR2 = A2;   // Left sensor

// Encoder pins
int encoderPinA = A1;
int encoderPinB = A4;

// =========================
// ENCODER / DISTANCE VARS
// =========================
volatile long encoderCount = 0;      // total pulses counted
int lastEncoderA = LOW;

float radius_of_wheel = 2.47;        // cm (your value)
double circumference = 2 * 3.14159 * radius_of_wheel;
const int PULSES_PER_REV = 20;       // <-- adjust this to your encoder
int distance = 0;                    // distance in cm (int for display)

// =========================
// TIMED STOP STATE
// =========================
bool stopStarted = false;        // stop has begun (we are currently stopped)
bool stopFinished = false;       // we already did the stop, don't do again
unsigned long stopStartMillis = 0;
*/
// =========================
// DRIVE PARAMETERS
// =========================
int baseSpeed = 180;  // 0–255 motor speed

// =========================
// MOTOR CONTROL FUNCTIONS
// =========================
void stopMotors() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
}

void forward() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  analogWrite(ENA, baseSpeed);
  analogWrite(ENB, baseSpeed);
}

void backward() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  analogWrite(ENA, baseSpeed);
  analogWrite(ENB, baseSpeed);
}

void left() {
  // Left turn: left wheel slower/back, right wheel forward
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);    // left backwards
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);     // right forwards
  analogWrite(ENA, baseSpeed);
  analogWrite(ENB, baseSpeed);
}

void right() {
  // Right turn: right wheel slower/back, left wheel forward
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);     // left forwards
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);    // right backwards
  analogWrite(ENA, baseSpeed);
  analogWrite(ENB, baseSpeed);
}
/*
// =========================
// ENCODER / DISTANCE
// =========================
void countdistance() {
  int currentA = digitalRead(encoderPinA);
  if (currentA != lastEncoderA) {
    // Rising edge
    if (currentA == HIGH) {
      int currentB = digitalRead(encoderPinB);
      if (currentB == LOW) {
        encoderCount++;   // one direction
      } else {
        encoderCount--;   // opposite direction (if needed)
      }
      // update distance in cm
      float revolutions = (float)encoderCount / (float)PULSES_PER_REV;
      float dist_cm = revolutions * circumference;
      if (dist_cm < 0) dist_cm = 0;
      distance = (int)dist_cm;
    }
    lastEncoderA = currentA;
  }
}
/*
/*
// =========================
// TIMED STOP STATE MACHINE
// =========================
void updateTimedStop() {
  // 1) If we haven't done the stop yet, and distance >= target -> start stop
  if (!stopFinished && !stopStarted && distance >= X0_CM) {
    stopStarted = true;
    stopStartMillis = millis();
    stopMotors();   // make sure we actually stop
  }

  // 2) If we are currently stopping, check if stop time has elapsed
  if (stopStarted && !stopFinished) {
    if (millis() - stopStartMillis >= STOP_DURATION_MS) {
      stopFinished = true;   // from now on, just continue line following
      stopStarted = false;
    }
  }
}
*/
// =========================
// BLUETOOTH HANDLER
// =========================
void handleBluetooth() {
  // Read all available characters from HC-05
  while (BT.available()) {
    char cmd = BT.read();
    cmd = toupper(cmd);

   /**/ if (cmd == 'A') {
      // AUTO mode: line following + timed stop
      manualMode = false;
      stopMotors();
      BT.println("Mode: AUTO (line follow)");
    }
    else if (cmd == 'M') {
      // MANUAL mode: ignore IR, use F/L/R/S
      manualMode = true;
      stopMotors();
      BT.println("Mode: MANUAL");
    }
    else if (manualMode) {
      // Only accept direct driving commands in MANUAL mode
      switch (cmd) {
        case 'F':
          forward();
          BT.println("Forward");
          break;

        case 'B':
          backward();
          BT.println("Backward");
          break;

        case 'L':
          left();
          BT.println("Left");
          break;

        case 'R':
          right();
          BT.println("Right");
          break;

        case 'S':
          stopMotors();
          BT.println("Stop");
          break;

        default:
          BT.println("Commands: A,M,F,B,L,R,S");
          break;
      }
    }
    // In AUTO mode, ignore F/B/L/R/S so the line-follow logic stays in charge
  }
}

// =========================
// LINE FOLLOWING LOGIC
// =========================
/*void drive() {
  int irRight = digitalRead(IR1);
  int irLeft  = digitalRead(IR2);

  // NOTE:
  // Depending on your sensor:
  //   - Some give LOW on black line, HIGH on white
  //   - Some do the opposite
  // Adjust the comparisons (== LOW / == HIGH) if behaviour is reversed.
  bool rightOnLine = (irRight == LOW);  // change LOW/HIGH as needed
  bool leftOnLine  = (irLeft  == LOW);  // change LOW/HIGH as needed

  if (leftOnLine && rightOnLine) {
    // Both sensors see line -> go straight
    forward();
  } else if (leftOnLine && !rightOnLine) {
    // Line more to the left -> turn left
    left();
  } else if (!leftOnLine && rightOnLine) {
    // Line more to the right -> turn right
    right();
  } else {
    // No line detected -> stop (or you can keep last direction if preferred)
    stopMotors();
  }
}
*/
// =========================
// SETUP
// =========================
void setup() {
  // Motor pins
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);

  

  BT.println("BT ready. A=auto, M=manual, F/B/L/R/S in manual");

  // Start message on LCD
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Grp ");
  lcd.print(GROUP_NUMBER);
  lcd.setCursor(0, 1);
  lcd.print("50=");
  lcd.print(X0_CM);
  lcd.print("cm");
  delay(2000);
  lcd.clear();

  stopMotors();
}

// =========================
// MAIN LOOP
// =========================
void loop() {
  // 1. Always check Bluetooth first (may change mode or command movement)
  handleBluetooth();

 /* // 2. MANUAL MODE: ignore line-following & timed stop
  if (manualMode) {
    // Still count distance if you want
    countdistance();

    // LCD: show distance/time, tag with "M"
    lcd.setCursor(0, 0);
    lcd.print("Dist:");
    lcd.print(distance);
    lcd.print("cm  ");

    lcd.setCursor(0, 1);
    lcd.print("Time:");
    lcd.print(millis() / 1000);
    lcd.print("s M ");
    lcd.print(" ");

    delay(20);
    return;  // skip auto logic
  }

  / 3. AUTO MODE: line-following + timed stop
  countdistance();     // update distance first
  updateTimedStop();   // decide whether to be moving or stopped

  if (stopStarted) {
    stopMotors();
  } else {
    drive();
  }

  // LCD display: distance and total time (A = Auto)
  lcd.setCursor(0, 0);
  lcd.print("Dist:");
  lcd.print(distance);
  lcd.print("cm  ");

  lcd.setCursor(0, 1);
  lcd.print("Time:");
  lcd.print(millis() / 1000);
  lcd.print("s A ");
  lcd.print(" ");

  delay(20);
  */
}
