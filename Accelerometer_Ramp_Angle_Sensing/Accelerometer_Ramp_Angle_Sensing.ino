#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

// --- LCD Setup ---
LiquidCrystal_I2C lcd(0x27, 16, 2);

// --- Motor Pin Definitions ---
const int IN1 = 10;
const int IN2 = 9;
const int IN3 = 8;
const int IN4 = 7;
const int ENA = 6;
const int ENB = 5;

// --- Tuning ---
const int MOTOR_SPEED = 230;  

// --- Sensor Objects & Variables ---
Adafruit_MPU6050 mpu;
unsigned long lastTime = 0;
float currentRotation = 0; // Yaw (Z-axis rotation)
float currentTilt = 0;     // Pitch (X-axis tilt)

// --- Sequence Control ---
int currentStep = 0;
unsigned long stepStartTime = 0;
bool finalDisplaySet = false; // Flag for final LCD screen

// --- New Angle Storage ---
float maxRampAngle = 0; // Changed name to 'max' to be more accurate

void setup() {
  Serial.begin(115200);

  // 1. Initialize LCD
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Init Sensors...");

  // 2. Initialize Motors
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT); pinMode(ENB, OUTPUT);

  // 3. Initialize MPU6050
  if (!mpu.begin()) {
    lcd.clear();
    lcd.print("MPU Not Found!");
    while (1);
  }
  
  // Configure MPU settings
  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  // 4. Prepare for start
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Tilt:");
  lcd.setCursor(0, 1); lcd.print("Rot :");
  
  lastTime = millis();
  stepStartTime = millis();
  
  moveForward();
}

void loop() {
  // --- 1. Update Sensors (Always runs) ---
  updateSensors();
  
  // Only update live LCD data if the sequence is not finished
  if (currentStep < 3) {
    updateLiveLCD();
  }

  // --- 2. Handle Movement Sequence ---
  unsigned long timeInStep = millis() - stepStartTime;

  switch (currentStep) {
    case 0: // Move Forward (CLIMBING PHASE)
      // >>> MODIFICATION: Continuously capture the highest angle seen <<<
      if (abs(currentTilt) > abs(maxRampAngle)) {
        maxRampAngle = currentTilt;
      }

      if (timeInStep >= 1500) { 
        stopMotors();
        currentStep++; 
        stepStartTime = millis();
      }
      break;

    case 1: // Stop for 1 second (Pause at top)
      if (timeInStep >= 1000) {
        // We do NOT capture angle here, because we might be flat now.
        // We use the 'maxRampAngle' captured during Case 0.
        
        currentRotation = 0; // Reset rotation for the turn
        spinRight();
        currentStep++;
      }
      break;

    case 2: // Turn 360 degrees
      if (abs(currentRotation) >= 357) {
        stopMotors();
        currentStep++;
      }
      break;

    case 3: // Stopped Forever - Final Display Mode
      if (!finalDisplaySet) {
        lcd.clear();
        
        // Display 1: The Max Ramp Angle
        lcd.setCursor(0, 0); 
        lcd.print("Max Angle:");
        lcd.print(int(abs(maxRampAngle))); // Use abs() to remove negative sign
        lcd.print((char)223); // Degree symbol
        
        // Display 2: Completed status
        lcd.setCursor(0, 1);
        lcd.print("Task Complete");
        
        finalDisplaySet = true;
      }
      stopMotors();
      break;
  }
}

// ---------------------------------------------------------
// Helper Functions
// ---------------------------------------------------------

void updateSensors() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  unsigned long currentTime = millis();
  float deltaTime = (currentTime - lastTime) / 1000.0; 
  lastTime = currentTime;

  // --- Calculate Tilt ---
  // If your sensor is flat on the table, X is 0. 
  // Tilted up, X becomes negative or positive depending on mounting.
  // The 9.8 divisor normalizes gravity to 1g.
  currentTilt = a.acceleration.x * (180.0 / 3.14159) / 9.8; 

  // --- Calculate Rotation ---
  float gyroRateDeg = g.gyro.z * (180.0 / 3.14159);
  currentRotation -= (gyroRateDeg * deltaTime); 
}

void updateLiveLCD() {
  lcd.setCursor(6, 0);
  lcd.print("    "); 
  lcd.setCursor(6, 0);
  lcd.print(int(currentTilt));

  lcd.setCursor(6, 1);
  lcd.print("    "); 
  lcd.setCursor(6, 1);
  lcd.print(int(currentRotation));
}

void moveForward() {
  analogWrite(ENA, MOTOR_SPEED);
  analogWrite(ENB, MOTOR_SPEED);
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
}

void spinRight() {
  analogWrite(ENA, MOTOR_SPEED);
  analogWrite(ENB, MOTOR_SPEED);
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW); 
  digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH); 
}

void stopMotors() {
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
  analogWrite(ENA, 0);    analogWrite(ENB, 0);
}