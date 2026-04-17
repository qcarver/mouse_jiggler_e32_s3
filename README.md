# ESP32-S3 USB Mouse Jiggler

A USB HID mouse device that periodically moves the cursor to prevent screen lock, screensavers, and sleep mode.

## Features

- **Automatic Jiggling**: Moves cursor every 30 seconds (configurable)
- **Subtle Movement**: Small 4-pixel movement that returns to original position
- **Toggle Control**: Press BOOT button (GPIO0) to enable/disable
- **LED Indicator**: Shows jiggler state (on/off)
- **Plug-and-Play**: Works on any OS without drivers

## Hardware Requirements

- ESP32-S3 development board (e.g., ESP32-S3-DevKitC)
- USB cable (data capable)

## Wiring

Most ESP32-S3 boards have the USB connector wired to the native USB pins. No additional wiring needed.

| Function | GPIO | Notes |
|----------|------|-------|
| Toggle Button | GPIO0 | BOOT button (built-in on most boards) |
| Status LED | GPIO48 | RGB LED on S3 DevKit (change for your board) |

## Configuration

Edit `main/mouse_jiggler.c` to adjust:

```c
#define JIGGLE_INTERVAL_MS  30000   // Time between jiggles (ms)
#define JIGGLE_DISTANCE     4       // Movement distance (pixels)
#define LED_GPIO            GPIO_NUM_48  // Change for your board
```

## Building

```bash
# Set target to ESP32-S3
idf.py set-target esp32s3

# Build
idf.py build

# Flash and monitor
idf.py -p /dev/ttyUSB0 flash monitor
```

## Usage

1. Flash the firmware to your ESP32-S3
2. Connect the USB port to your computer
3. The device will appear as "Mouse Jiggler" in your OS
4. LED ON = Jiggler active, LED OFF = Jiggler paused
5. Press BOOT button to toggle on/off

## How It Works

The device:
1. Enumerates as a standard USB HID Mouse
2. Every 30 seconds, sends a small cursor movement (+4 pixels)
3. Immediately moves back (-4 pixels) to minimize disruption
4. This activity resets the OS idle timer

## Troubleshooting

**Device not recognized:**
- Ensure you're using the USB port connected to the S3's native USB pins
- Some boards have separate USB ports for UART and native USB

**LED not working:**
- The default LED_GPIO (48) is for ESP32-S3-DevKitC with RGB LED
- Check your board's schematic and update the GPIO number

## License

MIT License - Use freely for any purpose.
