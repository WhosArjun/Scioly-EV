#include <math.h>

// ==========================================
// SCIENCE OLYMPIAD EV 2027
// Arduino Nano ESP32
// Cytron MDD10A
// START BUTTON + FORWARD + BACKWARD
// ==========================================

// ---------- PIN ASSIGNMENTS ----------

const int START_BUTTON = 2;

const int PWM1 = 3;
const int DIR1 = 4;

const int PWM2 = 9;
const int DIR2 = 10;

// ---------- TARGET DISTANCES ----------

// Enter the ACTUAL real-world distances (in meters) for each leg
const float FORWARD_METERS = 3;   // Distance to drive forward
const float BACKWARD_METERS = 2;   // Distance to drive backward (change as needed)

// Calibrated Linear Regression: Code Distance = m * Desired Meters + b
// Scaled for MAX_PWM = 220: 1.75 * (180 / 220) = 1.43
const float CALIBRATION_SLOPE = 1.43;
const float CALIBRATION_INTERCEPT = -0.1;

// ---------- MOTION SETTINGS ----------

const float MAX_SPEED = 0.8;        // m/s (internal timing scale—leave at 0.8)
const float ACCELERATION = 0.9;     // m/s^2

const int MAX_PWM = 220;            // Locked at 220

// ---------- STRAIGHT-LINE TRIM ----------
// Assumes Motor 1 is the LEFT wheel.
// If veering RIGHT: decrease slightly (e.g., 0.94, 0.93)
// If veering LEFT:  increase slightly (e.g., 0.96, 0.97)
const float MOTOR1_TRIM_FWD = 0.925; 
const float MOTOR1_TRIM_REV = 0.925; 

// ---------- MOTOR DIRECTIONS ----------

// Motor 1
const int MOTOR1_FORWARD = HIGH;

// Motor 2 is reversed
const int MOTOR2_FORWARD = LOW;

// ---------- STATE VARIABLES ----------

bool started = false;

float currentDistance = 0.0;
float currentSpeed = 0.0;

unsigned long previousTime = 0;

// ==========================================
// DISTANCE CALIBRATION
// ==========================================

float metersToCodeDistance(float desiredMeters) {
  if (desiredMeters == 0.0) return 0.0;
  float sign = (desiredMeters > 0.0) ? 1.0 : -1.0;
  float calibrated = (CALIBRATION_SLOPE * fabs(desiredMeters)) + CALIBRATION_INTERCEPT;
  return sign * calibrated;
}

// ==========================================
// MOTOR CONTROL
// ==========================================

void stopMotors() {

  analogWrite(PWM1, 0);
  analogWrite(PWM2, 0);

}

void setMotorSpeed(float speed, bool forward) {

  speed = constrain(speed, 0.0, MAX_SPEED);

  int basePwm = (int)((speed / MAX_SPEED) * MAX_PWM);
  int pwm1 = basePwm;
  int pwm2 = basePwm;

  if (forward) {

    digitalWrite(DIR1, MOTOR1_FORWARD);
    digitalWrite(DIR2, MOTOR2_FORWARD);
    pwm1 = (int)(basePwm * MOTOR1_TRIM_FWD);

  } else {

    digitalWrite(DIR1, !MOTOR1_FORWARD);
    digitalWrite(DIR2, !MOTOR2_FORWARD);
    pwm1 = (int)(basePwm * MOTOR1_TRIM_REV);

  }

  analogWrite(PWM1, pwm1);
  analogWrite(PWM2, pwm2);

}

// ==========================================
// INITIALIZATION
// ==========================================

void setup() {

  Serial.begin(9600);

  pinMode(START_BUTTON, INPUT_PULLUP);

  pinMode(PWM1, OUTPUT);
  pinMode(DIR1, OUTPUT);

  pinMode(PWM2, OUTPUT);
  pinMode(DIR2, OUTPUT);

  stopMotors();

  Serial.println("EV INITIALIZED");
  Serial.println("WAITING FOR START BUTTON");

}

// ==========================================
// START BUTTON
// ==========================================

bool waitForStart() {

  if (digitalRead(START_BUTTON) == LOW) {

    delay(50);

    if (digitalRead(START_BUTTON) == LOW) {

      Serial.println("START BUTTON PRESSED!");

      // Wait until button is released
      while (digitalRead(START_BUTTON) == LOW) {
        delay(10);
      }

      return true;

    }

  }

  return false;

}

// ==========================================
// TRAPEZOIDAL MOTION PROFILE
// ==========================================

void runTrapezoidalMotion(float desiredMeters) {

  bool forward = desiredMeters > 0;

  // Convert desired real-world meters into calibrated code distance
  float distanceToTravel = fabs(metersToCodeDistance(desiredMeters));

  currentDistance = 0.0;
  currentSpeed = 0.0;

  previousTime = millis();

  if (forward) {
    Serial.println("MOVING FORWARD");
  } else {
    Serial.println("MOVING BACKWARD");
  }

  while (currentDistance < distanceToTravel) {

    unsigned long currentTime = millis();

    float dt = (currentTime - previousTime) / 1000.0;

    previousTime = currentTime;

    if (dt <= 0.0) {
      continue;
    }

    float remainingDistance =
      distanceToTravel - currentDistance;

    // Calculate braking speed
    float brakingSpeed =
      sqrt(2.0 * ACCELERATION * remainingDistance);

    float desiredSpeed =
      min(MAX_SPEED, brakingSpeed);

    // Acceleration and deceleration
    if (currentSpeed < desiredSpeed) {

      currentSpeed += ACCELERATION * dt;

      currentSpeed = min(currentSpeed, desiredSpeed);

    } else {

      currentSpeed -= ACCELERATION * dt;

      currentSpeed = max(currentSpeed, desiredSpeed);

    }

    // Update estimated distance
    currentDistance += currentSpeed * dt;

    setMotorSpeed(currentSpeed, forward);

  }

  stopMotors();

  Serial.println("MOVEMENT COMPLETE");

}

// ==========================================
// COMPLETE EV SEQUENCE
// ==========================================

void runEV() {

  Serial.println("EV STARTING");

  // STEP 1: FORWARD
  runTrapezoidalMotion(FORWARD_METERS);

  stopMotors();

  Serial.println("STOPPING FOR 1 SECOND");

  delay(1000);

  // STEP 2: BACKWARD
  runTrapezoidalMotion(-BACKWARD_METERS);

  stopMotors();

  Serial.println("EV SEQUENCE COMPLETE");

}

// ==========================================
// MAIN LOOP
// ==========================================

void loop() {

  if (!started) {

    stopMotors();

    if (waitForStart()) {

      started = true;

      delay(200);

      runEV();

    }

  }

}
