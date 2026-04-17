# Mouse Jiggler Project - Handoff Sheet

## Project Overview
**Created:** March 26, 2026  
**Purpose:** USB HID mouse jiggler that prevents screen lock/sleep  
**Target Hardware:** ESP32-S3 (any board with USB-C)

---

## Project Location
```
/home/qcarver/Dev/mouse_jiggler/
```

## Files Created

| File | Purpose |
|------|---------|
| `CMakeLists.txt` | Project-level CMake config |
| `sdkconfig.defaults` | ESP32-S3 + TinyUSB HID settings |
| `README.md` | Full documentation |
| `main/CMakeLists.txt` | Component registration |
| `main/mouse_jiggler.c` | Main application code |
| `main/usb_descriptors.c` | USB device identity & HID descriptors |
| `main/idf_component.yml` | Pulls `esp_tinyusb` from component registry |

---

## How It Works

1. Device enumerates as USB HID Mouse ("Mouse Jiggler")
2. Every 30 seconds, moves cursor +4px then -4px (imperceptible)
3. This resets OS idle timer, preventing lock/screensaver
4. Press BOOT button (GPIO0) to toggle on/off
5. LED (GPIO48) indicates active state

---

## Configuration (in mouse_jiggler.c)

```c
#define JIGGLE_INTERVAL_MS  30000   // 30 seconds between jiggles
#define JIGGLE_DISTANCE     4       // Pixels to move
#define BUTTON_GPIO         GPIO_NUM_0   // BOOT button
#define LED_GPIO            GPIO_NUM_48  // Change for your board!
```

**Note:** GPIO48 is the RGB LED on ESP32-S3-DevKitC. Check your board's pinout.

---

## Build Instructions

```bash
cd /home/qcarver/Dev/mouse_jiggler

# Set target (only needed once)
idf.py set-target esp32s3

# Build
idf.py build

# Flash (hold BOOT, press RESET, release BOOT, then run:)
idf.py -p /dev/ttyACM0 flash

# Monitor (won't work after HID takes over USB)
idf.py -p /dev/ttyACM0 monitor
```

---

## Single USB Port Explained

Your ESP32-S3 has ONE USB-C port but TWO USB controllers:

| Controller | Purpose | When Active |
|------------|---------|-------------|
| USB Serial/JTAG | Flashing + serial monitor | ROM bootloader mode |
| USB OTG | Your HID mouse application | Normal app execution |

**Flashing procedure:**
1. Hold BOOT button
2. Press and release RESET
3. Release BOOT button
4. Run `idf.py flash`
5. Press RESET to run your app

After app boots, the device becomes a HID mouse and serial monitor won't work.

---

## Requirements

- **ESP-IDF:** Version 5.0 or later (for esp_tinyusb component)
- **Hardware:** ESP32-S3 board with native USB

---

## Potential Improvements

1. **Add USB CDC** alongside HID for serial logging while running
2. **Configurable timing** via NVS storage
3. **Different jiggle patterns** (circle, random)
4. **Web config** via WiFi AP for settings

---

## Troubleshooting

| Issue | Solution |
|-------|----------|
| Build fails on TinyUSB | Ensure ESP-IDF 5.x, run `idf.py set-target esp32s3` first |
| Device not recognized | Use native USB port, not UART. Try different cable. |
| Can't flash | Hold BOOT → press RESET → release BOOT → flash |
| LED doesn't work | Change `LED_GPIO` to match your board |

---

## Key Code Sections

**Sending mouse movement** (mouse_jiggler.c ~line 70):
```c
static void send_mouse_report(int8_t x, int8_t y, int8_t wheel, uint8_t buttons)
```

**Jiggle action** (mouse_jiggler.c ~line 80):
```c
static void jiggle_mouse(void)
```

**USB initialization** (mouse_jiggler.c ~line 145):
```c
ESP_ERROR_CHECK(tinyusb_driver_install(&tusb_cfg));
```

---

*Good luck with your mouse jiggler!*
