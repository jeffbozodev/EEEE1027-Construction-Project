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
// IR SENSORS (1 = Black/Line, 0 = White/Floor)
// =========================
const int IR_LEFT  = A2;
const int IR_RIGHT = A3;

// =========================
// SPEED SETTINGS
// =========================
const int MOVE_SPEED = 150; // Speed for moving forward
const int TURN_SPEED = 120; // Speed for making turns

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
  int L = digitalRead(IR_LEFT);
  int R = digitalRead(IR_RIGHT);

  if (L == 1 && R == 1) {
    // Both sensors on line: Move Forward
    moveForward();
  } 
  else if (L == 1 && R == 0) {
    // Only Left sensor on line: Turn Left
    turnLeft();
  } 
  else if (L == 0 && R == 1) {
    // Only Right sensor on line: Turn Right
    turnRight();
  } 
  else {
    // Both sensors off the line: Stop (or search)
    stopMotors();
  }
}

// =========================
// MOTOR CONTROL FUNCTIONS
// =========================

void moveForward() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH); 
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH); 
  analogWrite(ENA, MOVE_SPEED);
  analogWrite(ENB, MOVE_SPEED);
}

void turnLeft() {
  // To turn left: Stop/Slow left motor, keep right motor going
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW); // Stop Left
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH); // Forward Right
  analogWrite(ENA, 0);
  analogWrite(ENB, TURN_SPEED);
}

void turnRight() {
  // To turn right: Keep left motor going, stop/slow right motor
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH); // Forward Left
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW); // Stop Right
  analogWrite(ENA, TURN_SPEED);
  analogWrite(ENB, 0);
}

void stopMotors() {
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}