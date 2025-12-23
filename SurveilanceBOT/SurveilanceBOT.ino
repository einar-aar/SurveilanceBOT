#include <Servo.h>
#include <math.h>

const int trigPin = 9;
const int echoPin = 10;
const int servoPin = 6;
const int ledBlinkPin = 4;
const int ledSolidPin = 3;


const int thresholdCm = 30;

Servo myServo;

const unsigned long periodMs = 7000;
const unsigned long servoUpdateMs = 15;

unsigned long lastServoUpdate = 0;

int currentAngle = 0;

bool wasBlocked = false;
unsigned long tOffsetMs = 0;
unsigned long pausedVirtMs = 0;

const unsigned long blinkIntervalMs = 300;
unsigned long lastBlinkToggle = 0;
bool blinkState = false;


void setup() {
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  myServo.attach(servoPin);
  myServo.write(currentAngle);

  pinMode(ledBlinkPin, OUTPUT);
  pinMode(ledSolidPin, OUTPUT);

  digitalWrite(ledBlinkPin, LOW);
  digitalWrite(ledSolidPin, HIGH);


  Serial.begin(9600);
}


int readDistanceCm() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  unsigned long duration = pulseIn(echoPin, HIGH, 30000UL);
  if (duration == 0) return -1;

  int cm = (int)(duration * 0.0343 / 2.0);
  return cm;
}


bool objectWithin(int limitCm) {
  int cm = readDistanceCm();
  if (cm < 0) return false;
  return (cm <= limitCm);
}

void updateServoSweepSmooth() {
  unsigned long now = millis();
  if (now - lastServoUpdate < servoUpdateMs) return;
  lastServoUpdate = now;

  unsigned long virtMs = now - tOffsetMs;

  float x = (virtMs % periodMs) / (float)periodMs;
  float angleF = 90.0f - 90.0f * cosf(2.0f * 3.1415926f * x);

  currentAngle = (int)(angleF + 0.5f);
  myServo.write(currentAngle);
}

void blinkBlockedLEDs() {
  unsigned long now = millis();
  if (now - lastBlinkToggle >= blinkIntervalMs) {
    lastBlinkToggle = now;
    blinkState = !blinkState;
    digitalWrite(ledBlinkPin, blinkState ? HIGH : LOW);
  }
}

void solidFreeLEDs(bool on) {
  digitalWrite(ledSolidPin, on ? HIGH : LOW);
  digitalWrite(ledBlinkPin, LOW);
}

void loop() {
  int cm = readDistanceCm();
  bool blocked = (cm > 0 && cm <= thresholdCm);

  if (blocked) {
    
    blinkBlockedLEDs();
    digitalWrite(ledSolidPin, LOW);

    if (!wasBlocked) {
      unsigned long now = millis();
      pausedVirtMs = now - tOffsetMs;
      wasBlocked = true;
    }

  } else {
    
    digitalWrite(ledBlinkPin, LOW);
    solidFreeLEDs(true);

    if (wasBlocked) {
      unsigned long now = millis();
      tOffsetMs = now - pausedVirtMs;
      wasBlocked = false;
    }

    updateServoSweepSmooth();
  }
}



