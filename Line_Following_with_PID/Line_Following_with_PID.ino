// =========================
// MOTOR PINS
// =========================
const int IN1 = 19; 
const int IN2 = 2;  
const int IN3 = 12; 
const int IN4 = 13; 
const int ENA = 3;  
const int ENB = 11; 

// =========================
// IR SENSORS (0 = white, 1 = black)
// =========================
const int IR_LEFT  = A2;
const int IR_RIGHT = A3;

// =========================
// PID CONSTANTS
// =========================
float Kp = 50.0;  // Proportional: How hard to turn when off-line
float Ki = 0.01;  // Integral: Corrects lingering errors
float Kd = 20.0;  // Derivative: Prevents overshooting/wobbling

// =========================
// GLOBAL VARIABLES
// =========================
const int BASE_SPEED = 150; 
const int MAX_SPEED  = 200;

float error = 0;
float lastError = 0;
float integral = 0;
float derivative = 0;
float output = 0;

void setup() {
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);

  pinMode(IR_LEFT, INPUT);
  pinMode(IR_RIGHT, INPUT);
  
  stopMotors();
}

void loop() {
  calculatePID();
  applyMotors();
  delay(10); // Small delay for stability
}

// =========================
// PID LOGIC
// =========================
void calculatePID() {
  int L = digitalRead(IR_LEFT);
  int R = digitalRead(IR_RIGHT);

  // Determine Error based on sensor states
  // Assuming 1 = Black (Line), 0 = White (Floor)
  if (L == 1 && R == 1)      error = 0;   // Perfectly centered
  else if (L == 1 && R == 0) error = -1;  // Veered right, needs to go left
  else if (L == 0 && R == 1) error = 1;   // Veered left, needs to go right
  else                       error = lastError; // Both off line, keep doing what we did

  // PID Formula
  integral = integral + error;
  derivative = error - lastError;
  
  output = (Kp * error) + (Ki * integral) + (Kd * derivative);
  
  lastError = error;
}

// =========================
// MOTOR CONTROL
// =========================
void applyMotors() {
  int leftSpeed  = BASE_SPEED + output;
  int rightSpeed = BASE_SPEED - output;

  // Constrain speeds to valid PWM range
  leftSpeed  = constrain(leftSpeed, 0, MAX_SPEED);
  rightSpeed = constrain(rightSpeed, 0, MAX_SPEED);

  // Set Directions (Forward)
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH); 
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH); 

  analogWrite(ENA, leftSpeed);
  analogWrite(ENB, rightSpeed);
}

void stopMotors() {
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}