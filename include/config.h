#pragma once

#include <Arduino.h>

// --- Peer / Link settings ---
// Replace with your receiver's Wi-Fi MAC (station interface) in hex bytes
static uint8_t PEER_MAC[6] = {0x24, 0x6F, 0x28, 0x00, 0x00, 0x00}; // TODO: set your receiver MAC

// WiFi channel: ESP-NOW works best when both peers are on the same fixed channel
// Common 2.4GHz channels are 1-13. Ensure both TX and RX use the same channel.
constexpr uint8_t WIFI_CHANNEL = 6; // set same number on RX

// Send loop timing (Hz)
constexpr uint16_t TX_RATE_HZ = 50; // 50 Hz

// Optional: enable ESPNOW encryption if you also set the same key on RX
constexpr bool USE_ESPNOW_ENCRYPTION = false;
static const uint8_t ESPNOW_KEY[16] = { // 16 bytes
  0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15
};

// Output mapping for channels (1000..2000 typical RC microseconds equivalent)
constexpr int CH_OUT_MIN = 1000;
constexpr int CH_OUT_CENTER = 1500;
constexpr int CH_OUT_MAX = 2000;

// UI tuning
constexpr float SMOOTH_ALPHA = 0.15f; // not used yet in touch version

// Touch/Display pins are configured in TFT_eSPI_User_Setup.h
// This project uses on-screen virtual joysticks instead of analog inputs.
