#include <WiFi.h>
#include <ESPAsyncWebServer.h>

// ================= WiFi AP =================
const char* ssid = "ESP32-Car";
const char* password = "12345678";

// ================= Motor pins =================
// Left motor
#define IN1 12
#define IN2 14
#define ENA 13
// Right motor
#define IN3 4
#define IN4 2
#define ENB 15

// ================= Speed =================
int speed_linear = 130;
int speed_rot    = 110;
const int SPEED_MIN  = 60;
const int SPEED_MAX  = 255;
const int SPEED_STEP = 10;

// Giảm tốc bánh phía "bên trong cua" khi đi chéo (0-100%)
const int DIAG_SCALE = 70; // 70% -> cua mượt
static inline int diagScale(int v){ return v * DIAG_SCALE / 100; }
static inline int clamp(int v, int lo, int hi){ return v<lo?lo:(v>hi?hi:v); }

// ============ Đảo hướng steer tiến ============
const bool INVERT_STEER = true; // true: forward-left giảm bánh PHẢI

// ================= Server =================
AsyncWebServer server(80);

// ================= Mode =================
enum UIMode { MODE_MANUAL=0, MODE_LINE=1, MODE_AVOID=2 };
volatile UIMode currentMode = MODE_MANUAL;
static bool lineInited = false;
bool line_mode = false;
bool avoid_mode = false;

// ================= Khai báo hàm từ do_line.h =================
extern void do_line_setup();
extern void do_line_loop();
extern void do_line_abort();

// ================= Khai báo hàm tránh vật cản =================
extern void setupAvoidMode();
extern void loopAvoidMode();
extern void stopAvoidMode();

// ================= Khai báo hàm ultrasonic =================
extern void ultrasonicSetup();
extern float readDistanceCM();

// ================= UI =================
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="vi">
<head>
    <meta charset="utf-8">
    <meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no">
    <title>ESP32 Car Control</title>
    <style>
        :root {
            --bg: #0f172a;
            --card: #111827;
            --muted: #94a3b8;
            --txt: #e5e7eb;
            --acc: #22c55e;
            --rot: #3b82f6;
            --stop: #ef4444;
        }
        
        * {
            box-sizing: border-box;
            touch-action: manipulation;
        }
        
        html, body {
            height: 100%;
            margin: 0;
            padding: 0;
            overflow: hidden;
        }
        
        body {
            font-family: ui-sans-serif, system-ui, Arial;
            background: radial-gradient(1200px 800px at 50% -10%, #1f2937 0%, var(--bg) 60%);
            color: var(--txt);
            display: flex;
            flex-direction: column;
            padding: 10px;
            min-height: 100vh;
            -webkit-tap-highlight-color: transparent;
        }
        
        .container {
            display: flex;
            flex-direction: column;
            width: 100%;
            height: 100%;
            max-width: 500px;
            margin: 0 auto;
            gap: 15px;
        }
        
        .card {
            background: linear-gradient(180deg, #0b1220 0%, var(--card) 100%);
            border: 1px solid #1f2937;
            border-radius: 16px;
            padding: 20px;
            box-shadow: 0 10px 30px rgba(0,0,0,.35);
            width: 100%;
        }
        
        .header {
            text-align: center;
            margin-bottom: 20px;
        }
        
        h1 {
            margin: 0 0 5px;
            font-size: 24px;
            color: var(--txt);
        }
        
        .mode-display {
            display: flex;
            align-items: center;
            justify-content: center;
            gap: 10px;
            margin-bottom: 20px;
            flex-wrap: wrap;
        }
        
        .mode-label {
            font-size: 14px;
            color: var(--muted);
        }
        
        .mode-value {
            background: #0b1220;
            border: 1px solid #1f2937;
            border-radius: 20px;
            padding: 6px 15px;
            font-size: 14px;
            color: var(--acc);
            font-weight: 600;
        }
        
        .speed-display {
            display: flex;
            justify-content: center;
            gap: 30px;
            margin: 20px 0;
            padding: 15px;
            background: #0b1220;
            border: 1px solid #1f2937;
            border-radius: 12px;
        }
        
        .speed-item {
            text-align: center;
            flex: 1;
        }
        
        .speed-label {
            font-size: 12px;
            color: var(--muted);
            margin-bottom: 5px;
        }
        
        .speed-value {
            font-size: 24px;
            font-weight: bold;
        }
        
        .lin-value {
            color: var(--acc);
        }
        
        .rot-value {
            color: var(--rot);
        }
        
        /* Grid cho các nút điều chỉnh tốc độ */
        .speed-controls {
            display: grid;
            grid-template-columns: 1fr 1fr 1fr 1fr;
            gap: 10px;
            margin-bottom: 25px;
        }
        
        .speed-btn {
            appearance: none;
            border: 0;
            border-radius: 10px;
            padding: 12px 5px;
            font-size: 16px;
            font-weight: 600;
            color: #0b1220;
            cursor: pointer;
            background: linear-gradient(180deg, #e5e7eb, #cbd5e1);
            box-shadow: 0 3px 0 rgba(0,0,0,.25);
            transition: transform .05s, filter .15s, box-shadow .15s;
            user-select: none;
            -webkit-user-select: none;
            touch-action: manipulation;
        }
        
        .speed-btn:active {
            transform: translateY(2px);
            box-shadow: 0 1px 0 rgba(0,0,0,.25);
            filter: brightness(1.03);
        }
        
        .speed-btn.lin {
            background: linear-gradient(180deg, #34d399, #22c55e);
        }
        
        .speed-btn.rot {
            background: linear-gradient(180deg, #93c5fd, #3b82f6);
        }
        
        .speed-btn:disabled {
            opacity: 0.5;
            cursor: not-allowed;
        }
        
        /* Bố cục hình chữ thập */
        .cross-controls {
            display: grid;
            grid-template-columns: repeat(3, 1fr);
            grid-template-rows: repeat(3, 1fr);
            gap: 10px;
            margin: 20px auto;
            width: 100%;
            max-width: 300px;
            aspect-ratio: 1/1;
        }
        
        .cross-controls .btn {
            padding: 15px 5px;
            font-size: 22px;
            display: flex;
            align-items: center;
            justify-content: center;
            min-height: 70px;
        }
        
        /* Vị trí các nút */
        .up-btn {
            grid-column: 2;
            grid-row: 1;
        }
        
        .left-btn {
            grid-column: 1;
            grid-row: 2;
        }
        
        .stop-btn {
            grid-column: 2;
            grid-row: 2;
            padding: 20px 5px !important;
            font-size: 26px !important;
        }
        
        .right-btn {
            grid-column: 3;
            grid-row: 2;
        }
        
        .down-btn {
            grid-column: 2;
            grid-row: 3;
        }
        
        .btn {
            appearance: none;
            border: 0;
            border-radius: 15px;
            font-weight: 600;
            color: #0b1220;
            cursor: pointer;
            background: linear-gradient(180deg, #e5e7eb, #cbd5e1);
            box-shadow: 0 4px 0 rgba(0,0,0,.25);
            transition: transform .05s, filter .15s, box-shadow .15s;
            width: 100%;
            user-select: none;
            -webkit-user-select: none;
            touch-action: manipulation;
        }
        
        .btn.acc {
            background: linear-gradient(180deg, #34d399, #22c55e);
        }
        
        .btn.rot {
            background: linear-gradient(180deg, #93c5fd, #3b82f6);
        }
        
        .btn.stop {
            background: linear-gradient(180deg, #fb7185, #ef4444);
            color: #fff;
        }
        
        .btn:disabled {
            opacity: 0.5;
            cursor: not-allowed;
        }
        
        .btn.active {
            transform: translateY(2px);
            box-shadow: 0 2px 0 rgba(0,0,0,.25);
            filter: brightness(1.03);
        }
        
        .mode-selector {
            display: flex;
            justify-content: center;
            gap: 10px;
            margin-top: 20px;
            padding: 15px;
            background: #0b1220;
            border: 1px solid #1f2937;
            border-radius: 12px;
        }
        
        .mode-btn {
            padding: 10px 20px;
            border: none;
            border-radius: 10px;
            background: #1f2937;
            color: var(--txt);
            font-size: 14px;
            font-weight: 500;
            cursor: pointer;
            transition: all 0.2s;
            flex: 1;
            text-align: center;
        }
        
        .mode-btn.active {
            background: var(--acc);
            color: #0b1220;
            font-weight: 600;
        }
        
        .overlay {
            position: fixed;
            inset: 0;
            background: rgba(0,0,0,.35);
            display: none;
            align-items: center;
            justify-content: center;
            pointer-events: none;
            z-index: 1000;
        }
        
        .overlay.show {
            display: flex;
        }
        
        .overlay .box {
            background: #0b1220;
            border: 1px solid #1f2937;
            border-radius: 12px;
            padding: 12px 14px;
            color: var(--txt);
            font-size: 14px;
            max-width: 300px;
            margin: 20px;
            text-align: center;
        }
        
        /* Hiệu ứng khi chạm */
        @media (max-width: 767px) {
            .cross-controls .btn {
                padding: 12px 5px;
                font-size: 20px;
                min-height: 60px;
            }
            
            .stop-btn {
                padding: 18px 5px !important;
                font-size: 24px !important;
            }
            
            .speed-value {
                font-size: 20px;
            }
            
            .speed-btn {
                padding: 10px 5px;
                font-size: 14px;
            }
        }
    </style>
</head>
<body>
    <div class="container">
        <div class="card">
            <div class="header">
                <h1>ESP32 Car Control</h1>
            </div>
            
            <div class="mode-display">
                <div class="mode-label">Mode:</div>
                <div id="modeBadge" class="mode-value">Manual</div>
            </div>
            
            <!-- Hiển thị tốc độ -->
            <div class="speed-display">
                <div class="speed-item">
                    <div class="speed-label">LINEAR</div>
                    <div id="linDisplay" class="speed-value lin-value">150</div>
                </div>
                <div class="speed-item">
                    <div class="speed-label">ROTATIONAL</div>
                    <div id="rotDisplay" class="speed-value rot-value">150</div>
                </div>
            </div>
            
            <!-- 4 nút điều chỉnh tốc độ -->
            <div class="speed-controls">
                <button class="speed-btn lin" data-path="/speed/lin/down">Lin −</button>
                <button class="speed-btn lin" data-path="/speed/lin/up">Lin +</button>
                <button class="speed-btn rot" data-path="/speed/rot/down">Rot −</button>
                <button class="speed-btn rot" data-path="/speed/rot/up">Rot +</button>
            </div>
            
            <!-- Điều khiển hình chữ thập -->
            <div class="cross-controls">
                <button class="btn acc hold up-btn" data-path="/forward">↑</button>
                <button class="btn rot hold left-btn" data-path="/left">←</button>
                <button class="btn stop stop-btn" id="stopBtn" data-path="/stop">■</button>
                <button class="btn rot hold right-btn" data-path="/right">→</button>
                <button class="btn acc hold down-btn" data-path="/backward">↓</button>
            </div>
            
            <!-- Chọn chế độ -->
            <div class="mode-selector">
                <button class="mode-btn" data-mode="manual">Manual</button>
                <button class="mode-btn" data-mode="line">Line Follow</button>
                <button class="mode-btn" data-mode="avoid">Obstacle Avoid</button>
            </div>
        </div>
    </div>
    
    <div id="overlay" class="overlay">
        <div class="box">Line follow mode active. Manual controls locked.</div>
    </div>
    
    <script>
        // Ngăn menu ngữ cảnh trên di động
        document.addEventListener('contextmenu', e => e.preventDefault());
        
        // Ngăn zoom không mong muốn
        document.addEventListener('touchstart', function(e) {
            if (e.touches.length > 1) e.preventDefault();
        }, { passive: false });
        
        const overlay = document.getElementById('overlay');
        const modeBadge = document.getElementById('modeBadge');
        const linDisplay = document.getElementById('linDisplay');
        const rotDisplay = document.getElementById('rotDisplay');
        const modeBtns = document.querySelectorAll('.mode-btn');
        const speedBtns = document.querySelectorAll('.speed-btn');
        
        // Biến lưu giá trị hiện tại
        let currentLinSpeed = 150;
        let currentRotSpeed = 150;
        let currentMode = 'manual';
        const minSpeed = 0;
        const maxSpeed = 255;
        const step = 10; // Bước tăng/giảm mỗi lần bấm
        
        function uiLock(isLocked) {
            overlay.classList.toggle('show', isLocked);
            document.querySelectorAll('.hold, #stopBtn, .speed-btn').forEach(b => b.disabled = isLocked);
            
            if (isLocked) {
                overlay.querySelector('.box').textContent = 
                    currentMode === 'line' 
                    ? 'Line follow mode active. Manual controls locked.'
                    : 'Obstacle avoid mode active. Manual controls locked.';
            }
        }
        
        function updateSpeedDisplay() {
            linDisplay.textContent = currentLinSpeed;
            rotDisplay.textContent = currentRotSpeed;
        }
        
        function updateModeButtons(mode) {
            modeBtns.forEach(btn => {
                if (btn.dataset.mode === mode) {
                    btn.classList.add('active');
                } else {
                    btn.classList.remove('active');
                }
            });
        }
        
        async function send(path) {
            try {
                await fetch(path, { signal: AbortSignal.timeout(2000) });
                return true;
            } catch(e) {
                console.error('Error sending command:', e);
                return false;
            }
        }
        
        // Hàm cập nhật tốc độ cục bộ và gửi lên server
        async function updateSpeed(type, direction) {
            if (currentMode !== 'manual') return;
            
            let newValue;
            if (type === 'lin') {
                newValue = direction === 'up' 
                    ? Math.min(currentLinSpeed + step, maxSpeed)
                    : Math.max(currentLinSpeed - step, minSpeed);
                
                if (newValue !== currentLinSpeed) {
                    currentLinSpeed = newValue;
                    linDisplay.textContent = currentLinSpeed;
                    
                    // Gửi lệnh tăng/giảm lên server
                    await send(`/speed/lin/${direction}`);
                }
            } 
            else if (type === 'rot') {
                newValue = direction === 'up'
                    ? Math.min(currentRotSpeed + step, maxSpeed)
                    : Math.max(currentRotSpeed - step, minSpeed);
                
                if (newValue !== currentRotSpeed) {
                    currentRotSpeed = newValue;
                    rotDisplay.textContent = currentRotSpeed;
                    
                    // Gửi lệnh tăng/giảm lên server
                    await send(`/speed/rot/${direction}`);
                }
            }
        }
        
        // Đồng bộ giá trị từ server
        async function refreshSpeed() {
            try {
                const controller = new AbortController();
                const timeoutId = setTimeout(() => controller.abort(), 3000);
                
                const r = await fetch('/speed', { signal: controller.signal });
                clearTimeout(timeoutId);
                
                const text = await r.text();
                const match = text.match(/Lin: (\d+) \| Rot: (\d+)/);
                if (match) {
                    const lin = parseInt(match[1]);
                    const rot = parseInt(match[2]);
                    
                    // Cập nhật giá trị cục bộ
                    currentLinSpeed = lin;
                    currentRotSpeed = rot;
                    
                    // Cập nhật hiển thị
                    updateSpeedDisplay();
                }
            } catch(e) {
                if (e.name !== 'AbortError') {
                    console.error('Error refreshing speed:', e);
                }
            }
        }
        
        async function refreshMode() {
            try {
                const r = await fetch('/getMode', { signal: AbortSignal.timeout(2000) });
                const m = await r.text();
                currentMode = m;
                modeBadge.textContent = m.charAt(0).toUpperCase() + m.slice(1);
                updateModeButtons(m);
                uiLock(m !== 'manual');
            } catch(e) {
                console.error('Error refreshing mode:', e);
            }
        }
        
        // Xử lý nút chọn chế độ
        modeBtns.forEach(btn => {
            btn.addEventListener('click', async () => {
                const mode = btn.dataset.mode;
                try {
                    const r = await fetch('/setMode?m=' + mode, { signal: AbortSignal.timeout(2000) });
                    const m = await r.text();
                    currentMode = m;
                    modeBadge.textContent = m.charAt(0).toUpperCase() + m.slice(1);
                    updateModeButtons(m);
                    uiLock(m !== 'manual');
                } catch(e) {
                    console.error('Error changing mode:', e);
                }
            });
        });
        
        // Xử lý nút điều chỉnh tốc độ - CẬP NHẬT QUAN TRỌNG
        speedBtns.forEach(btn => {
            btn.addEventListener('click', async (e) => {
                e.preventDefault();
                if (currentMode !== 'manual') return;
                
                const path = btn.dataset.path;
                // Phân tích path để biết loại và hướng
                const parts = path.split('/');
                const type = parts[2]; // 'lin' hoặc 'rot'
                const direction = parts[3]; // 'up' hoặc 'down'
                
                // Cập nhật ngay lập tức trên giao diện
                await updateSpeed(type, direction);
            });
        });
        
        let activeHold = { btn: null, pointerId: null };
        
        function guardManual(handler) {
            return function(e) {
                if(currentMode !== 'manual') {
                    e.preventDefault();
                    return;
                }
                return handler(e);
            };
        }
        
        document.querySelectorAll('.hold').forEach(btn => {
            btn.addEventListener('touchstart', guardManual(e => {
                e.preventDefault();
                activeHold = { btn, pointerId: e.touches[0].identifier };
                btn.classList.add('active');
                send(btn.dataset.path);
            }), { passive: false });
            
            btn.addEventListener('pointerdown', guardManual(e => {
                e.preventDefault();
                activeHold = { btn, pointerId: e.pointerId };
                btn.classList.add('active');
                btn.setPointerCapture(e.pointerId);
                send(btn.dataset.path);
            }), { passive: false });
            
            const release = guardManual(e => {
                e.preventDefault();
                if(activeHold.btn === btn) {
                    btn.classList.remove('active');
                    send('/stop');
                    activeHold = { btn: null, pointerId: null };
                }
                try {
                    btn.releasePointerCapture(e.pointerId || (e.touches && e.touches[0]?.identifier));
                } catch(_) {}
            });
            
            btn.addEventListener('touchend', release, { passive: false });
            btn.addEventListener('touchcancel', release, { passive: false });
            btn.addEventListener('pointerup', release, { passive: false });
            btn.addEventListener('pointercancel', release, { passive: false });
            btn.addEventListener('pointerleave', release, { passive: false });
        });
        
        document.getElementById('stopBtn').addEventListener('pointerdown', guardManual(e => {
            e.preventDefault();
            send('/stop');
        }), { passive: false });
        
        document.getElementById('stopBtn').addEventListener('touchstart', guardManual(e => {
            e.preventDefault();
            send('/stop');
        }), { passive: false });
        
        // Khởi tạo
        refreshMode();
        refreshSpeed();
        updateModeButtons(currentMode);
        updateSpeedDisplay();
        
        // Cập nhật định kỳ từ server
        setInterval(refreshSpeed, 3000);
        
        // Phát hiện orientation change
        window.addEventListener('orientationchange', function() {
            setTimeout(() => {
                window.scrollTo(0, 0);
            }, 100);
        });
    </script>
</body>
</html>
)rawliteral";

// ================= Motion state =================
enum Motion { STOPPED, FWD, BWD, LEFT_TURN, RIGHT_TURN, FWD_LEFT, FWD_RIGHT, BACK_LEFT, BACK_RIGHT };
volatile Motion curMotion = STOPPED;

// ======= Prototypes
void forward(); void backward(); void left(); void right(); void stopCar();
void forwardLeft(); void forwardRight(); void backwardLeft(); void backwardRight();
void applyCurrentMotion();

// ================= Setup =================
void setup() {
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT); pinMode(ENB, OUTPUT);
  
  // Khởi tạo cảm biến siêu âm
  ultrasonicSetup();
  
  stopCar();

  Serial.begin(115200);
  WiFi.softAP(ssid, password);
  Serial.print("Hotspot IP: "); Serial.println(WiFi.softAPIP());

  // UI
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *req){ req->send_P(200, "text/html", index_html); });

  // Mode APIs
  server.on("/getMode", HTTP_GET, [](AsyncWebServerRequest* r){
    String modeStr;
    if (currentMode == MODE_LINE) modeStr = "line";
    else if (currentMode == MODE_AVOID) modeStr = "avoid";
    else modeStr = "manual";
    r->send(200, "text/plain", modeStr);
  });

  server.on("/setMode", HTTP_GET, [](AsyncWebServerRequest* r){
    if (!r->hasParam("m")) { r->send(400,"text/plain","manual"); return; }
    String m = r->getParam("m")->value();

    if (m=="line") {
      // Dừng mọi chế độ khác
      stopAvoidMode();
      stopCar();
      
      do_line_setup();
      currentMode = MODE_LINE;
      line_mode = true;
      avoid_mode = false;
      Serial.println("Chuyen sang che do Line follow");
    } 
    else if (m=="avoid") {
      // Dừng mọi chế độ khác
      if (currentMode == MODE_LINE) {
        do_line_abort();
      }
      stopCar();
      
      setupAvoidMode();
      currentMode = MODE_AVOID;
      avoid_mode = true;
      line_mode = false;
      Serial.println("Chuyen sang che do Obstacle Avoid");
    } 
    else {
      // Dừng mọi chế độ khác
      if (currentMode == MODE_LINE) {
        do_line_abort();
      }
      stopAvoidMode();
      stopCar();
      
      currentMode = MODE_MANUAL;
      line_mode = false;
      avoid_mode = false;
      Serial.println("Chuyen sang che do Manual");
    }
    r->send(200,"text/plain", m);
  });

  // Moves (Manual only)
  server.on("/forward",    HTTP_GET, [](AsyncWebServerRequest *r){ curMotion=FWD;        if(currentMode==MODE_MANUAL) forward();      r->send(200,"text/plain","OK"); });
  server.on("/backward",   HTTP_GET, [](AsyncWebServerRequest *r){ curMotion=BWD;        if(currentMode==MODE_MANUAL) backward();     r->send(200,"text/plain","OK"); });
  server.on("/left",       HTTP_GET, [](AsyncWebServerRequest *r){ curMotion=LEFT_TURN;  if(currentMode==MODE_MANUAL) left();         r->send(200,"text/plain","OK"); });
  server.on("/right",      HTTP_GET, [](AsyncWebServerRequest *r){ curMotion=RIGHT_TURN; if(currentMode==MODE_MANUAL) right();        r->send(200,"text/plain","OK"); });
  server.on("/stop",       HTTP_GET, [](AsyncWebServerRequest *r){ curMotion=STOPPED;    if(currentMode==MODE_MANUAL) stopCar();      r->send(200,"text/plain","OK"); });

  // Diagonals (Manual only)
  server.on("/fwd_left",   HTTP_GET, [](AsyncWebServerRequest *r){ curMotion=FWD_LEFT;   if(currentMode==MODE_MANUAL) forwardLeft();  r->send(200,"text/plain","OK"); });
  server.on("/fwd_right",  HTTP_GET, [](AsyncWebServerRequest *r){ curMotion=FWD_RIGHT;  if(currentMode==MODE_MANUAL) forwardRight(); r->send(200,"text/plain","OK"); });
  server.on("/back_left",  HTTP_GET, [](AsyncWebServerRequest *r){ curMotion=BACK_LEFT;  if(currentMode==MODE_MANUAL) backwardLeft(); r->send(200,"text/plain","OK"); });
  server.on("/back_right", HTTP_GET, [](AsyncWebServerRequest *r){ curMotion=BACK_RIGHT; if(currentMode==MODE_MANUAL) backwardRight();r->send(200,"text/plain","OK"); });

  // Speed (Manual only applyCurrentMotion)
  server.on("/speed/lin/up",   HTTP_GET, [](AsyncWebServerRequest *r){ speed_linear = clamp(speed_linear+SPEED_STEP, SPEED_MIN, SPEED_MAX); if(currentMode==MODE_MANUAL) applyCurrentMotion(); r->send(200,"text/plain","OK"); });
  server.on("/speed/lin/down", HTTP_GET, [](AsyncWebServerRequest *r){ speed_linear = clamp(speed_linear-SPEED_STEP, SPEED_MIN, SPEED_MAX); if(currentMode==MODE_MANUAL) applyCurrentMotion(); r->send(200,"text/plain","OK"); });
  server.on("/speed/rot/up",   HTTP_GET, [](AsyncWebServerRequest *r){ speed_rot    = clamp(speed_rot+SPEED_STEP,    SPEED_MIN, SPEED_MAX); if(currentMode==MODE_MANUAL) applyCurrentMotion(); r->send(200,"text/plain","OK"); });
  server.on("/speed/rot/down", HTTP_GET, [](AsyncWebServerRequest *r){ speed_rot    = clamp(speed_rot-SPEED_STEP,    SPEED_MIN, SPEED_MAX); if(currentMode==MODE_MANUAL) applyCurrentMotion(); r->send(200,"text/plain","OK"); });
  server.on("/speed",          HTTP_GET, [](AsyncWebServerRequest *r){
    String s = "Lin: " + String(speed_linear) + "  |  Rot: " + String(speed_rot);
    r->send(200,"text/plain", s);
  });

  server.begin();
}

void loop() {
  if (currentMode == MODE_LINE) {
    do_line_loop();
  } 
  else if (currentMode == MODE_AVOID) {
    loopAvoidMode();
  }
  else {
    if (line_mode) {
      stopCar();
      line_mode = false;
    }
    if (avoid_mode) {
      stopCar();
      avoid_mode = false;
    }
    // Manual: không cần lặp nhanh
    delay(5);
  }
}

// ================= Apply current motion (Manual) =================
void applyCurrentMotion(){
  switch(curMotion){
    case FWD:        forward(); break;
    case BWD:        backward(); break;
    case LEFT_TURN:  left(); break;
    case RIGHT_TURN: right(); break;
    case FWD_LEFT:   forwardLeft(); break;
    case FWD_RIGHT:  forwardRight(); break;
    case BACK_LEFT:  backwardLeft(); break;
    case BACK_RIGHT: backwardRight(); break;
    default:         stopCar(); break;
  }
}

// ================= Motor control (Manual) =================
void forward() {
  digitalWrite(IN1,HIGH); digitalWrite(IN2,LOW);
  digitalWrite(IN3,HIGH); digitalWrite(IN4,LOW);
  analogWrite(ENA, speed_linear);
  analogWrite(ENB, speed_linear);
}
void backward() {
  digitalWrite(IN1,LOW);  digitalWrite(IN2,HIGH);
  digitalWrite(IN3,LOW);  digitalWrite(IN4,HIGH);
  analogWrite(ENA, speed_linear);
  analogWrite(ENB, speed_linear);
}
void left() {  // quay tại chỗ
  digitalWrite(IN1,LOW);  digitalWrite(IN2,HIGH);
  digitalWrite(IN3,HIGH); digitalWrite(IN4,LOW);
  analogWrite(ENA, speed_rot);
  analogWrite(ENB, speed_rot);
}
void right() { // quay tại chỗ
  digitalWrite(IN1,HIGH); digitalWrite(IN2,LOW);
  digitalWrite(IN3,LOW);  digitalWrite(IN4,HIGH);
  analogWrite(ENA, speed_rot);
  analogWrite(ENB, speed_rot);
}
void stopCar() {
  digitalWrite(IN1,LOW); digitalWrite(IN2,LOW);
  digitalWrite(IN3,LOW); digitalWrite(IN4,LOW);
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
}

// ========= Diagonal steering (Manual) =========
void forwardLeft() {
  digitalWrite(IN1,HIGH); digitalWrite(IN2,LOW);
  digitalWrite(IN3,HIGH); digitalWrite(IN4,LOW);
  if (!INVERT_STEER) { // giảm TRÁI
    analogWrite(ENA, speed_linear);
    analogWrite(ENB, diagScale(speed_linear));
  } else {             // giảm PHẢI
    analogWrite(ENA, diagScale(speed_linear));
    analogWrite(ENB, speed_linear);
  }
}
void forwardRight() {
  digitalWrite(IN1,HIGH); digitalWrite(IN2,LOW);
  digitalWrite(IN3,HIGH); digitalWrite(IN4,LOW);
  if (!INVERT_STEER) { // giảm PHẢI
    analogWrite(ENA, diagScale(speed_linear));
    analogWrite(ENB, speed_linear);
  } else {             // giảm TRÁI
    analogWrite(ENA, speed_linear);
    analogWrite(ENB, diagScale(speed_linear));
  }
}
void backwardLeft() {
  digitalWrite(IN1,LOW);  digitalWrite(IN2,HIGH);
  digitalWrite(IN3,LOW);  digitalWrite(IN4,HIGH);
  analogWrite(ENA, diagScale(speed_linear)); // bánh PHẢI chậm hơn
  analogWrite(ENB, speed_linear);
}
void backwardRight() {
  digitalWrite(IN1,LOW);  digitalWrite(IN2,HIGH);
  digitalWrite(IN3,LOW);  digitalWrite(IN4,HIGH);
  analogWrite(ENA, speed_linear);
  analogWrite(ENB, diagScale(speed_linear)); // bánh TRÁI chậm hơn
}