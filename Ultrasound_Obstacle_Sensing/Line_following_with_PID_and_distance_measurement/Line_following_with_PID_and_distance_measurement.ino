#include <LiquidCrystal.h>

LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

// =========================
// CONFIG: set your group here
// =========================
const int GROUP_NUMBER = 50;      
const int X0_CM        = GROUP_NUMBER * 10;   
const unsigned long STOP_DURATION_MS =
    (GROUP_NUMBER % 2 == 0) ? 3000UL : 2000UL;

// Motor driver pins
const int IN1 = 19;   // Motor 1 IN1 (A5 as digital 19)
const int IN2 = 2;    // Motor 1 IN2
const int IN3 = 12;   // Motor 2 IN3
const int IN4 = 13;   // Motor 2 IN4

// Encoder pins
int encoderPinA = A1;
int encoderPinB = A4;

// Wheel & distance
float radius_of_wheel = 2.47;
double circumference = 2 * 3.14159 * radius_of_wheel;

int encoderCountA = 0;
int encoderCountB = 0;
int currentEncoderCountA = 0;
int currentEncoderCountB = 0;
int previousEncoderCountA = 0;
int previousEncoderCountB = 0;
int distance = 0;              // distance in "cm" (scaled by your formula)

// PWM pins
const int ENA = 3;
const int ENB = 11;

// IR sensors
const int IR1 = A2;   // Left sensor
const int IR2 = A3;   // Right sensor

// Speeds
const int SLOW = 0;
const int FAST = 255;
const int WALK = 100;

int r = 0;
int l = 0;

unsigned long timetaken = 0;
bool onstraight = false;

// >>> TIMED-STOP STATE
bool stopStarted = false;          // have we already started the timed stop?
bool stopFinished = false;         // has the timed stop completed?
unsigned long stopStartMillis = 0; // when we began stopping

// =========================
// MOTOR LOGIC
// =========================
void stopMotors() {              // >>> added helper
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

void right() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  analogWrite(ENA, FAST);
  analogWrite(ENB, FAST);

  r = 1;
  l = 0;
}

void left() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  analogWrite(ENA, FAST);
  analogWrite(ENB, FAST);

  l = 1;
  r = 0;
}

void forward() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  analogWrite(ENA, WALK);
  analogWrite(ENB, WALK);
}

// =========================
// HARD TURN (unchanged)
// =========================
void hardturn() {
  if (l == 1) {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);

    analogWrite(ENA, FAST);
    analogWrite(ENB, FAST);

    while (digitalRead(IR1) == 0 && digitalRead(IR2) == 1) {
    }
  }
  else if (r == 1) {
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);

    analogWrite(ENA, FAST);
    analogWrite(ENB, FAST);

    while (digitalRead(IR1) == 0 && digitalRead(IR2) == 1) {
    }
  }
}

// =========================
// LINE FOLLOWING
// =========================
void drive() {
  int leftIR  = digitalRead(IR1);   // 0 = white, 1 = black
  int rightIR = digitalRead(IR2);

  if (leftIR == 0 && rightIR == 1) {
    forward();

    if (!onstraight) {
      timetaken  = millis();
      onstraight = true;
    }

    if (millis() - timetaken >= 250) {
      hardturn();
      onstraight = false;
    }
  }
  else if (leftIR == 1 && rightIR == 1) {
    left();
    onstraight = false;
  }
  else if (leftIR == 0 && rightIR == 0) {
    right();
    onstraight = false;
  }
  else if (leftIR == 1 && rightIR == 0) {
    stopMotors();
    onstraight = false;
  }
}

// =========================
// DISTANCE CALCULATION
// =========================
void countdistance() {
  previousEncoderCountA = currentEncoderCountA;
  previousEncoderCountB = currentEncoderCountB;
  currentEncoderCountA = digitalRead(encoderPinA);
  currentEncoderCountB = digitalRead(encoderPinB);

  if (previousEncoderCountA != currentEncoderCountA) {
    encoderCountA++;
  }
  if (previousEncoderCountB != currentEncoderCountB) {
    encoderCountB++;
  }

  distance = ((encoderCountA + encoderCountB) / 2 * circumference / 1000) * (33.57);
}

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

// =========================
// SETUP & LOOP
// =========================
void setup() {
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);

  pinMode(IR1, INPUT);
  pinMode(IR2, INPUT);

  pinMode(encoderPinA, INPUT);
  pinMode(encoderPinB, INPUT);

  lcd.begin(16, 2);
  Serial.begin(9600);

  // Optional: show group info at start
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
}

void loop() {
  countdistance();     // update distance first
  updateTimedStop();   // decide whether to be moving or stopped

  if (stopStarted) {
    stopMotors();
  } else {
    drive();
  }

  // LCD display: distance and total time
  lcd.setCursor(0, 0);
  lcd.print("Dist:");
  lcd.print(distance);
  lcd.print("cm  ");

  lcd.setCursor(0, 1);
  lcd.print("Time:");
  lcd.print(millis() / 1000);
  lcd.print("s  ");

  delay(20);
}
