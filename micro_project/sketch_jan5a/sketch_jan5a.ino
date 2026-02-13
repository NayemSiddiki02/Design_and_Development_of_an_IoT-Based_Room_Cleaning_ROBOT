#include <AFMotor.h>
#include <Servo.h>

// ---------------- Motors ----------------
AF_DCMotor m1(1);
AF_DCMotor m2(2);
AF_DCMotor m3(3);
AF_DCMotor m4(4);

// ---------------- Servo -----------------
Servo myServo;

// ---------------- Ultrasonic ------------
#define TRIG_PIN A0
#define ECHO_PIN A1

// ---------------- Settings --------------
int obstacleDistance = 20;     // cm
int motorSpeed = 255;          // max 255
int backTimeMs = 2000;         // 2 seconds backward
int softLeftTimeMs = 900;      // forward + soft left duration (tune)
int leftSlowSpeed = 120;       // left side speed during soft-left (tune)

// ---------------- Distance Function -----
long getDistanceCM() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duration == 0) return 0;
  long distance = (duration * 0.034) / 2;
  return distance;
}

long readStableDistance() {
  long d1 = getDistanceCM(); delay(30);
  long d2 = getDistanceCM(); delay(30);
  long d3 = getDistanceCM(); delay(30);

  long sum = 0; int cnt = 0;
  if (d1 > 0) { sum += d1; cnt++; }
  if (d2 > 0) { sum += d2; cnt++; }
  if (d3 > 0) { sum += d3; cnt++; }
  if (cnt == 0) return 0;
  return sum / cnt;
}

// ---------------- Motor Moves -----------
// Forward mapping (as your setup): m1 FORWARD, m2-m4 BACKWARD

void applySpeedAll(int spd) {
  m1.setSpeed(spd);
  m2.setSpeed(spd);
  m3.setSpeed(spd);
  m4.setSpeed(spd);
}

void moveForward() {
  applySpeedAll(motorSpeed);
  m1.run(FORWARD);
  m2.run(BACKWARD);
  m3.run(BACKWARD);
  m4.run(BACKWARD);
}

void moveBackward() {
  applySpeedAll(motorSpeed);
  m1.run(BACKWARD);
  m2.run(FORWARD);
  m3.run(FORWARD);
  m4.run(FORWARD);
}

// Smooth left while moving forward (curve left, not spin)
void moveForwardSoftLeft() {
  // Right side fast, left side slow
  m1.setSpeed(motorSpeed);        // right
  m4.setSpeed(motorSpeed);        // right
  m2.setSpeed(leftSlowSpeed);     // left
  m3.setSpeed(leftSlowSpeed);     // left

  // forward directions
  m1.run(FORWARD);
  m2.run(BACKWARD);
  m3.run(BACKWARD);
  m4.run(BACKWARD);
}

void stopMotors() {
  m1.run(RELEASE);
  m2.run(RELEASE);
  m3.run(RELEASE);
  m4.run(RELEASE);
}

// ---------------- Setup -----------------
void setup() {
  Serial.begin(9600);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  applySpeedAll(motorSpeed);

  myServo.attach(10);
  myServo.write(90); // always front
  delay(800);
}

// ---------------- Loop ------------------
void loop() {
  // keep sensor facing front
  myServo.write(90);
  delay(120);

  long front = readStableDistance();

  Serial.print("Front: ");
  Serial.println(front);

  // ---- No obstacle ----
  if (front == 0 || front > obstacleDistance) {
    moveForward();
    delay(50);
  }
  // ---- Obstacle detected ----
  else {
    stopMotors();
    delay(150);

    // 1) Backward for 2 seconds
    moveBackward();
    delay(backTimeMs);

    stopMotors();
    delay(120);

    // 2) Go forward but curve left smoothly (ekটু ekটু kore left)
    moveForwardSoftLeft();
    delay(softLeftTimeMs);

    stopMotors();
    delay(120);
  }
}
