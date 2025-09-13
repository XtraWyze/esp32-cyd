# ESP32 CYD Touch ESP-NOW Transmitter

This project turns an ESP32 Cheap Yellow Display (ESP32-2432S028R) into a touch-based RC transmitter using ESP-NOW.

It draws two on-screen virtual joysticks and two buttons. Positions are packed into 4 RC-style channels (1000..2000) plus two switch bits and sent at 50 Hz.

## Hardware
- Board: ESP32-2432S028R (aka Cheap Yellow Display, 2.8" 320x240, resistive touch)
- No wiring required.

## Configure
Edit `include/config.h`:
- Set `PEER_MAC` to your receiver's Wi-Fi MAC (STA) address
- Ensure `WIFI_CHANNEL` matches the receiver
- Optionally enable encryption `USE_ESPNOW_ENCRYPTION` and set a 16-byte key on both ends

## Build with PlatformIO
- Environment: `env:esp32-cyd` in `platformio.ini`
- Required libs are fetched automatically: `TFT_eSPI` and `XPT2046_Touchscreen`

Upload:

```powershell
# In the workspace folder
pio run -e esp32-cyd -t upload
pio device monitor -b 115200
```

If upload fails, press and hold BOOT while starting upload.

## Touch UI
- Two circles are virtual sticks. Touch and drag to move. Release recenters.
- Two rectangles on right side are momentary buttons.

## Packet format
```
struct TxPacket {
  uint16_t seq;
  int16_t ch1; // left X (1000..2000)
  int16_t ch2; // left Y
  int16_t ch3; // right X
  int16_t ch4; // right Y
  uint8_t sw1; // 0/1
  uint8_t sw2; // 0/1
  uint8_t failsafe; // 0 ok
  uint8_t rssi; // placeholder
};
```

## Notes
- The TFT and touch pins are set in `include/TFT_eSPI_User_Setup.h`. Most CYD units use the ILI9341 controller with XPT2046 touch.
- If touch coordinates seem flipped, adjust `ts.setRotation()` (0-3) or screen rotation via `TFT_ROTATION` in the user setup.
- For best ESP-NOW reliability, lock both peers to the same Wi-Fi channel.

## Arduino IDE
To use in Arduino IDE instead of PlatformIO:
- Create a new sketch and copy `src/main.cpp` into it as `.ino`
- Install libraries: `TFT_eSPI` and `XPT2046_Touchscreen`
- Place `TFT_eSPI_User_Setup.h` content into Arduino's TFT_eSPI User_Setup override (see TFT_eSPI README) or define `TFT_eSPI_USER_SETUP_FILE` build flag
- Select Board: ESP32 Dev Module; set Upload Speed 921600; Partition Default
- Compile and upload

## Troubleshooting
- If display is blank: verify ILI9341 driver and pins in `TFT_eSPI_User_Setup.h`
- If touch doesn't respond: check `TOUCH_CS` and `TOUCH_IRQ`, and `ts.begin()` return.
- If ESP-NOW doesn't deliver: ensure `PEER_MAC` is correct and both devices are on the same channel.
