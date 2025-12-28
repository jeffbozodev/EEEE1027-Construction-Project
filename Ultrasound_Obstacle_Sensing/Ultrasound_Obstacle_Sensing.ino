#include <LiquidCrystal.h>

// =========================
// LCD
// =========================
LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

// =========================
// Motor driver pins
// =========================
const int IN1 = 19;   // Motor 1 IN1 (A5 as digital 19)
const int IN2 = 2;    // Motor 1 IN2
const int IN3 = 12;   // Motor 2 IN3
const int IN4 = 13;   // Motor 2 IN4

const int ENA = 3;    // PWM left motor
const int ENB = 11;   // PWM right motor

// =========================
// Ultrasonic SN-HC-SR04
// =========================
const int TRIG_PIN = 10;
const int ECHO_PIN = A0;

// =========================
// Speeds and thresholds
// =========================
const int FWD_SPEED          = 150;  // forward drive
const int TURN_SPEED         = 150;  // spin speed
const int OBSTACLE_STOP_CM   = 15;   // stop if closer than this
const int CLEAR_DISTANCE_CM  = 20;   // path is "clear" if farther than this

// =========================
// Motor helper functions
// =========================
void stopMotors() {
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

void driveForward() {
  // Left motor forward
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  // Right motor forward
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  analogWrite(ENA, FWD_SPEED);
  analogWrite(ENB, FWD_SPEED);
}

// Rotate robot to the right on the spot
void spinRight() {
  // Left motor forward
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  // Right motor backward
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  analogWrite(ENA, TURN_SPEED);
  analogWrite(ENB, TURN_SPEED);
}

// =========================
// Ultrasonic helpers
// =========================
long readUltrasonicCM() {
  // Trigger a 10 µs pulse
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // Read echo in microseconds (timeout 30 ms)
  long duration = pulseIn(ECHO_PIN, HIGH, 30000UL);
  if (duration == 0) {
    // No echo detected (timeout)
    return -1;
  }

  long distance_cm = (long)(duration * 0.0343 / 2.0);
  return distance_cm;
}

// =========================
// SETUP
// =========================
void setup() {
  Serial.begin(9600);

  // Motor pins
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);

  // Ultrasonic pins
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  // LCD
  lcd.begin(16, 2);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Task 3: Obstacle");
  lcd.setCursor(0, 1);
  lcd.print("Avoidance");
  delay(1000);
  lcd.clear();

  stopMotors();
}

// =========================
// LOOP
// =========================
void loop() {
  long distance = readUltrasonicCM();

  // Update LCD with distance
  lcd.setCursor(0, 0);
  lcd.print("Dist:");
  if (distance < 0) {
    lcd.print("----");
  } else {
    lcd.print(distance);
    lcd.print("cm ");
  }

  // Default behaviour: drive forward
  if (distance < 0 || distance > OBSTACLE_STOP_CM) {
    // No reading or obstacle far away
    lcd.setCursor(0, 1);
    lcd.print("Forward       ");
    driveForward();
  } else {
    // Obstacle too close, stop -> turn
    lcd.setCursor(0, 1);
    lcd.print("Obstacle! Turn");

    stopMotors();
    delay(200);

    // Rotate right until the path is clear
    while (true) {
      spinRight();
      delay(50);

      long d = readUltrasonicCM();
      lcd.setCursor(0, 0);
      lcd.print("Dist:");
      if (d < 0) {
        lcd.print("----");
      } else {
        lcd.print(d);
        lcd.print("cm ");
      }

      if (d < 0) {
        // if no echo keep spinning a bit
        continue;
      }

      if (d > CLEAR_DISTANCE_CM) {
        // clear path, continue straight
        break;
      }
    }

    stopMotors();
    delay(200);
  }

  delay(50);
}
