#include <Arduino.h>
#include "avoid_obstacle.h"
#include "ultrasonic.h"

// ================= Motor pins =================
#define IN1 12
#define IN2 14
#define ENA 13
#define IN3 4
#define IN4 2
#define ENB 15

// ================= HC-SR04 =================
// Đã chuyển sang file ultrasonic.cpp
const float OBSTACLE_TH_CM = 15.0f;     // 12cm - ngưỡng phát hiện vật cản

// ================= Biến trạng thái =================
volatile bool avoid_enabled = false;
volatile bool avoiding_now = false;

// ================= Tốc độ động cơ =================
const int SPEED_FORWARD = 160;
const int SPEED_BACKWARD = 150;
const int SPEED_TURN = 180;

// ================= Điều khiển động cơ đơn giản =================
void motorForward(int speed_val) {
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
  analogWrite(ENA, speed_val);
  analogWrite(ENB, speed_val);
}

void motorBackward(int speed_val) {
  digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH);
  analogWrite(ENA, speed_val);
  analogWrite(ENB, speed_val);
}

void motorLeft(int speed_val) {
  digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
  analogWrite(ENA, speed_val);
  analogWrite(ENB, speed_val);
}

void motorRight(int speed_val) {
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH);
  analogWrite(ENA, speed_val);
  analogWrite(ENB, speed_val);
}

void motorStop() {
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
}

// ================= Setup chế độ tránh vật cản =================
void setupAvoidMode() {
  // Cấu hình chân motor
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  
  avoid_enabled = true;
  avoiding_now = false;
  
  // Bắt đầu với tốc độ vừa phải
  motorForward(SPEED_FORWARD);
  delay(100); // Chờ ổn định
  
  Serial.println("Che do Obstacle Avoid da duoc khoi tao");
}

// ================= Loop chế độ tránh vật cản =================
void loopAvoidMode() {
  if (!avoid_enabled) {
    motorStop();
    return;
  }
  
  // Đọc khoảng cách (sử dụng hàm từ ultrasonic.cpp)
  float dist = readDistanceCM();
  
  // Kiểm tra vật cản
  if (dist > 0 && dist < OBSTACLE_TH_CM && !avoiding_now) {
    avoiding_now = true;
    
    Serial.print("Vat can phat hien: ");
    Serial.print(dist);
    Serial.println(" cm");
    
    // Thực hiện chuỗi hành động tránh vật cản
    // 1. Lùi lại
    Serial.println("Lui lai...");
    motorBackward(SPEED_BACKWARD);
    delay(400); // Lùi trong 800ms
    
    // 2. Quay phải 60 độ
    Serial.println("Quay phai 60 do...");
    motorRight(SPEED_TURN);
    delay(200); // Thời gian quay 60 độ (cần chỉnh lại theo thực tế)
    
    // 3. Tiếp tục đi thẳng
    Serial.println("Tiep tuc di thang...");
    motorForward(SPEED_FORWARD);
    
    // Đặt lại trạng thái
    avoiding_now = false;
    Serial.println("Da tranh vat can thanh cong");
  }
  
  // Nếu không có vật cản, tiếp tục đi thẳng
  else if (dist == -1 || dist >= OBSTACLE_TH_CM) {
    if (!avoiding_now) {
      motorForward(SPEED_FORWARD);
    }
  }
  
  delay(50); // Đọc cảm biến mỗi 50ms
}

// ================= Dừng chế độ tránh vật cản =================
void stopAvoidMode() {
  avoid_enabled = false;
  avoiding_now = false;
  motorStop();
  
  Serial.println("Che do Obstacle Avoid da duoc dung");
}