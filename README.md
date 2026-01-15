# ESP32 Autonomous Car Project

Dự án xe tự hành sử dụng ESP32 với 3 chế độ hoạt động chính: Điều khiển thủ công qua WiFi (Web Interface), Dò line tự động (PID Control) và Tránh vật cản.

## 🌟 Tính năng chính

1.  **Manual Mode (Điều khiển thủ công):**
    * Điều khiển qua giao diện Web (HTML/CSS/JS) mượt mà, responsive trên điện thoại.
    * Hỗ trợ di chuyển đa hướng: Tiến, Lùi, Trái, Phải và các hướng chéo (Diagonal).
    * Điều chỉnh tốc độ tuyến tính (Linear) và tốc độ xoay (Rotational) trực tiếp trên UI.
    * Cơ chế Safety: Xe tự dừng khi mất kết nối hoặc thả nút điều khiển.

2.  **Line Follow Mode (Dò line):**
    * Sử dụng thuật toán **PID** để bám line mượt mà.
    * Hỗ trợ cảm biến 5 mắt (TCRT5000).
    * Tích hợp Encoder để đo vận tốc thực tế và phản hồi cho bộ điều khiển.
    * Tự động phát hiện và dừng khi gặp vật cản trong lúc dò line.
    * Cơ chế phục hồi (Recovery) khi bị mất line.

3.  **Obstacle Avoidance Mode (Tránh vật cản):**
    * Sử dụng cảm biến siêu âm HC-SR04.
    * Logic tự động: Phát hiện vật cản (<15cm) -> Lùi lại -> Quay phải -> Tiếp tục di chuyển.

## 🛠 Phần cứng yêu cầu

* **Vi điều khiển:** ESP32 (NodeMCU/DevKit).
* **Mạch cầu H:** L298N hoặc tương đương.
* **Động cơ:** 2 x DC Motor giảm tốc (kèm Encoder là lợi thế cho chế độ PID).
* **Cảm biến Line:** Module 5 kênh (VD: TCRT5000 5-channel).
* **Cảm biến khoảng cách:** HC-SR04.
* **Nguồn:** Pin Li-ion 2S (7.4V) hoặc 3S (11.1V).

## 🔌 Sơ đồ nối dây (Pinout)

Cấu hình chân dựa trên file `main.ino`, `do_line.cpp` và `ultrasonic.cpp`:

| Thiết bị | Chân ESP32 | Chức năng |
| :--- | :--- | :--- |
| **Motor Left** | 12 | IN1 |
| | 14 | IN2 |
| | 13 | ENA (PWM) |
| **Motor Right** | 4 | IN3 |
| | 2 | IN4 |
| | 15 | ENB (PWM) |
| **Encoder Left** | 26 | Signal A/B |
| **Encoder Right** | 22 | Signal A/B |
| **Ultrasonic** | 21 | Trigger |
| | 19 | Echo |
| **Line Sensor** | 34 | L2 (Ngoài cùng trái) |
| | 32 | L1 (Trái) |
| | 33 | Middle (Giữa) |
| | 27 | R1 (Phải) |
| | 25 | R2 (Ngoài cùng phải) |

> **Lưu ý:** Các chân cảm biến Line và Encoder cần được cấp nguồn 3.3V hoặc 5V tùy loại module.

## 📂 Cấu trúc dự án

```text
├── main.ino            # File chính: Cấu hình WiFi, Web Server, xử lý logic chuyển Mode
├── ultrasonic.h        # Header: Khai báo hàm xử lý cảm biến siêu âm
├── ultrasonic.cpp      # Source: Đọc khoảng cách từ HC-SR04
├── do_line.h           # Header: Khai báo hàm dò line
├── do_line.cpp         # Source: Thuật toán PID, xử lý Encoder, điều khiển motor bám line
├── avoid_obstacle.h    # Header: Khai báo hàm tránh vật cản
└── avoid_obstacle.cpp  # Source: Logic né vật cản (Lùi -> Quay -> Đi tiếp)

🚀 Cài đặt và Sử dụng
1. Yêu cầu phần mềm

    Arduino IDE hoặc PlatformIO.

    Cài đặt Board ESP32 trong Arduino IDE.

    Cài đặt thư viện bắt buộc:

        ESPAsyncWebServer

        AsyncTCP

2. Nạp code

    Mở file main.ino.

    Kiểm tra và chỉnh sửa cấu hình SSID và PASSWORD trong main.ino nếu muốn thay đổi thông tin WiFi Hotspot.
    C++

    const char* ssid = "ESP32-Car";
    const char* password = "12345678";

    Biên dịch và nạp code xuống ESP32.

3. Vận hành

    Bật nguồn xe.

    Dùng điện thoại/Laptop kết nối vào WiFi:

        SSID: ESP32-Car

        Pass: 12345678

    Mở trình duyệt web, truy cập địa chỉ IP: 192.168.4.1

    Giao diện điều khiển sẽ hiện ra:

        Manual: Nhấn giữ các nút điều hướng để chạy.

        Line Follow: Nhấn nút chuyển chế độ, xe sẽ tự chạy theo vạch đen.

        Obstacle Avoid: Nhấn nút chuyển chế độ, xe tự chạy và né vật cản.

⚙️ Tùy chỉnh (PID Tuning)

Nếu xe bám line không mượt, hãy chỉnh sửa các tham số PID trong file do_line.cpp:
C++

// PID cho từng bánh
PID pidL{300.0f, 8.0f, 0.00f, ...}; // Kp, Ki, Kd
PID pidR{300.0f, 8.0f, 0.00f, ...};

    Kp: Độ nhạy với sai số (tăng nếu xe phản ứng chậm, giảm nếu xe lắc mạnh).

    Kd: Giảm dao động (tăng nếu xe bị lắc quanh line).

    Ki: Khắc phục sai số tĩnh (thường để nhỏ).

⚠️ Lưu ý an toàn

    Khi ở chế độ Line Follow hoặc Obstacle Avoid, các nút điều khiển thủ công sẽ bị khóa trên giao diện Web để đảm bảo an toàn.

    Nút STOP khẩn cấp trên giao diện Web hoạt động ở mọi chế độ.