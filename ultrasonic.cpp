#include <Arduino.h>
#include "ultrasonic.h"

// ================= HC-SR04 =================
#define TRIG_PIN 21
#define ECHO_PIN 19
const unsigned long US_TIMEOUT = 30000; // 30 ms

// ================= Hàm đọc khoảng cách =================
float readDistanceCM() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  
  unsigned long dur = pulseIn(ECHO_PIN, HIGH, US_TIMEOUT);
  if (dur == 0) return -1;
  return dur * 0.0343f / 2.0f;
}

// ================= Setup cảm biến siêu âm =================
void ultrasonicSetup() {
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  
  // Khởi tạo cảm biến
  digitalWrite(TRIG_PIN, LOW);
  delay(50);
}