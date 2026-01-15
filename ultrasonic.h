#pragma once
#include <Arduino.h>

// Hàm đọc khoảng cách từ cảm biến HC-SR04
float readDistanceCM();

// Hàm khởi tạo cảm biến siêu âm
void ultrasonicSetup();