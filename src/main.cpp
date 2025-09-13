#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include "config.h"

// Display and touch
TFT_eSPI tft;
XPT2046_Touchscreen ts(TOUCH_CS, TOUCH_IRQ);

// Screen size
constexpr int SCR_W = 320;
constexpr int SCR_H = 240;

// Virtual control layout
struct StickArea {
  int cx, cy;  // center
  int r;       // radius
  int valueX;  // -500..+500
  int valueY;  // -500..+500
  bool active;
};

StickArea leftStick  = { 80,  SCR_H/2, 60, 0, 0, false};
StickArea rightStick = { SCR_W-80, SCR_H/2, 60, 0, 0, false};

// Two buttons on top/bottom right
struct ButtonArea {
  int x, y, w, h; // rectangle
  bool state;
};

ButtonArea btn1 = { SCR_W-70, 10, 60, 40, false };
ButtonArea btn2 = { SCR_W-70, SCR_H-50, 60, 40, false };

// Packet structure
#pragma pack(push,1)
struct TxPacket {
  uint16_t seq;
  int16_t ch1; // left X mapped 1000..2000
  int16_t ch2; // left Y
  int16_t ch3; // right X
  int16_t ch4; // right Y
  uint8_t sw1; // 0/1
  uint8_t sw2; // 0/1
  uint8_t failsafe; // 0 ok, 1 fs
  uint8_t rssi; // placeholder
};
#pragma pack(pop)

volatile uint16_t g_seq = 0;

// Helpers
static inline int16_t map_to_rc(int v) { // v in [-500,500]
  long out = map(v, -500, 500, CH_OUT_MIN, CH_OUT_MAX);
  return (int16_t)constrain(out, CH_OUT_MIN, CH_OUT_MAX);
}

void drawUI() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("ESP-NOW Touch TX", SCR_W/2, 10, 2);

  // Sticks outlines
  tft.drawCircle(leftStick.cx, leftStick.cy, leftStick.r, TFT_DARKGREY);
  tft.drawCircle(rightStick.cx, rightStick.cy, rightStick.r, TFT_DARKGREY);

  // Buttons
  tft.drawRect(btn1.x, btn1.y, btn1.w, btn1.h, TFT_YELLOW);
  tft.drawString("SW1", btn1.x + btn1.w/2, btn1.y + btn1.h/2, 2);

  tft.drawRect(btn2.x, btn2.y, btn2.w, btn2.h, TFT_YELLOW);
  tft.drawString("SW2", btn2.x + btn2.w/2, btn2.y + btn2.h/2, 2);
}

void drawStick(StickArea &s) {
  // erase area inside circle
  tft.fillCircle(s.cx, s.cy, s.r-1, TFT_BLACK);
  tft.drawCircle(s.cx, s.cy, s.r, TFT_DARKGREY);
  int px = s.cx + (s.valueX * (s.r-8)) / 500;
  int py = s.cy - (s.valueY * (s.r-8)) / 500;
  tft.fillCircle(px, py, 6, TFT_CYAN);
}

void drawButtons() {
  tft.fillRect(btn1.x+1, btn1.y+1, btn1.w-2, btn1.h-2, btn1.state ? TFT_GREEN : TFT_BLACK);
  tft.drawRect(btn1.x, btn1.y, btn1.w, btn1.h, TFT_YELLOW);
  tft.drawString("SW1", btn1.x + btn1.w/2, btn1.y + btn1.h/2, 2);

  tft.fillRect(btn2.x+1, btn2.y+1, btn2.w-2, btn2.h-2, btn2.state ? TFT_GREEN : TFT_BLACK);
  tft.drawRect(btn2.x, btn2.y, btn2.w, btn2.h, TFT_YELLOW);
  tft.drawString("SW2", btn2.x + btn2.w/2, btn2.y + btn2.h/2, 2);
}

bool pointInCircle(int x, int y, const StickArea &s) {
  long dx = x - s.cx; long dy = y - s.cy;
  return (dx*dx + dy*dy) <= (long)s.r * s.r;
}

bool pointInRect(int x, int y, const ButtonArea &b) {
  return x >= b.x && x <= (b.x+b.w) && y >= b.y && y <= (b.y+b.h);
}

void updateTouch() {
  if (!ts.touched()) {
    // When released, ease back to center
    leftStick.active = false; rightStick.active = false;
    // small decay to center
    leftStick.valueX *= 0.9f; leftStick.valueY *= 0.9f;
    rightStick.valueX *= 0.9f; rightStick.valueY *= 0.9f;
    return;
  }
  TS_Point p = ts.getPoint();
  // XPT2046 raw to screen: library already uses calibration via setRotation.
  // We will map using tft.getRotation()==1 landscape.
  int x = p.x; int y = p.y;
  // The XPT lib with rotation(1) typically returns coords 0..320 / 0..240. If not, adjust below.
  x = constrain(x, 0, SCR_W-1);
  y = constrain(y, 0, SCR_H-1);

  if (pointInCircle(x, y, leftStick)) {
    leftStick.active = true;
    int dx = x - leftStick.cx;
    int dy = y - leftStick.cy;
    float mag = sqrtf(dx*dx + dy*dy);
    if (mag > leftStick.r) { dx = dx * leftStick.r / mag; dy = dy * leftStick.r / mag; }
    leftStick.valueX = (dx * 500) / leftStick.r;
    leftStick.valueY = (-dy * 500) / leftStick.r;
  } else if (pointInCircle(x, y, rightStick)) {
    rightStick.active = true;
    int dx = x - rightStick.cx;
    int dy = y - rightStick.cy;
    float mag = sqrtf(dx*dx + dy*dy);
    if (mag > rightStick.r) { dx = dx * rightStick.r / mag; dy = dy * rightStick.r / mag; }
    rightStick.valueX = (dx * 500) / rightStick.r;
    rightStick.valueY = (-dy * 500) / rightStick.r;
  } else if (pointInRect(x, y, btn1)) {
    btn1.state = true;
  } else if (pointInRect(x, y, btn2)) {
    btn2.state = true;
  } else {
    // touching elsewhere does nothing
  }
}

void clearButtonLatchIfReleased() {
  if (!ts.touched()) {
    // latch behavior: on release, keep state until next touch toggles? For simplicity, momentary
    btn1.state = false;
    btn2.state = false;
  }
}

void onSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
  // Optionally draw a tiny indicator
  static uint32_t last = 0; (void)last;
}

bool initEspNow() {
  WiFi.mode(WIFI_STA);
  // lock channel to avoid roaming
  esp_wifi_set_promiscuous(true);
  esp_wifi_set_channel(WIFI_CHANNEL, WIFI_SECOND_CHAN_NONE);
  esp_wifi_set_promiscuous(false);

  if (esp_now_init() != ESP_OK) return false;

  if (USE_ESPNOW_ENCRYPTION) {
    if (esp_now_set_pmk(ESPNOW_KEY) != ESP_OK) return false;
  }

  esp_now_register_send_cb(onSent);

  esp_now_peer_info_t peer{};
  memcpy(peer.peer_addr, PEER_MAC, 6);
  peer.channel = WIFI_CHANNEL;
  peer.encrypt = USE_ESPNOW_ENCRYPTION;
  if (esp_now_add_peer(&peer) != ESP_OK) return false;

  return true;
}

void setup() {
  Serial.begin(115200);
  delay(100);

  tft.init();
  tft.setRotation(TFT_ROTATION);
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);

  if (!ts.begin()) {
    tft.drawString("Touch init failed", SCR_W/2, SCR_H/2, 2);
  }
  ts.setRotation(1); // match screen rotation

  drawUI();

  if (!initEspNow()) {
    tft.setTextColor(TFT_RED, TFT_BLACK);
    tft.drawString("ESP-NOW init failed", SCR_W/2, SCR_H/2 + 20, 2);
  }
}

void loop() {
  static uint32_t last_ui = 0;
  static uint32_t last_tx = 0;
  uint32_t now = millis();

  updateTouch();
  clearButtonLatchIfReleased();

  if (now - last_ui > 20) { // ~50 FPS UI refresh max
    drawUI();
    drawStick(leftStick);
    drawStick(rightStick);
    drawButtons();
    last_ui = now;
  }

  // Transmit at TX_RATE_HZ
  uint32_t interval = 1000 / TX_RATE_HZ;
  if (now - last_tx >= interval) {
    last_tx = now;
    TxPacket pkt{};
    pkt.seq = g_seq++;
    pkt.ch1 = map_to_rc(leftStick.valueX);
    pkt.ch2 = map_to_rc(leftStick.valueY);
    pkt.ch3 = map_to_rc(rightStick.valueX);
    pkt.ch4 = map_to_rc(rightStick.valueY);
    pkt.sw1 = btn1.state ? 1 : 0;
    pkt.sw2 = btn2.state ? 1 : 0;
    pkt.failsafe = 0; // could set 1 if no touch for some time
    pkt.rssi = 0;

    esp_now_send(PEER_MAC, (uint8_t*)&pkt, sizeof(pkt));
  }
}
