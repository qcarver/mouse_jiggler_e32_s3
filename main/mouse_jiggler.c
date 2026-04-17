/* USB Mouse Jiggler for ESP32-S3
 * 
 * This device appears as a USB HID mouse and periodically moves
 * the cursor slightly to prevent screen lock/sleep.
 * 
 * GPIO0 (BOOT button on most dev boards): Toggle jiggler on/off
 * Built-in LED: Indicates jiggler active state
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/timers.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "tinyusb.h"
#include "class/hid/hid_device.h"

static const char *TAG = "mouse_jiggler";

// Configuration
#define JIGGLE_INTERVAL_MS      30000   // Move mouse every 30 seconds
#define JIGGLE_DISTANCE         4       // Pixels to move (small, subtle movement)
#define BUTTON_GPIO             GPIO_NUM_0  // BOOT button on most ESP32-S3 boards
#define LED_GPIO                GPIO_NUM_48 // RGB LED data pin on many S3 boards (or use GPIO2)

// State
static bool jiggler_enabled = true;
static TimerHandle_t jiggle_timer = NULL;
static int8_t jiggle_direction = 1;  // Alternates between 1 and -1

// HID Report Descriptor for a standard mouse
const uint8_t hid_report_descriptor[] = {
    0x05, 0x01,        // Usage Page (Generic Desktop)
    0x09, 0x02,        // Usage (Mouse)
    0xA1, 0x01,        // Collection (Application)
    0x09, 0x01,        //   Usage (Pointer)
    0xA1, 0x00,        //   Collection (Physical)
    0x05, 0x09,        //     Usage Page (Button)
    0x19, 0x01,        //     Usage Minimum (Button 1)
    0x29, 0x03,        //     Usage Maximum (Button 3)
    0x15, 0x00,        //     Logical Minimum (0)
    0x25, 0x01,        //     Logical Maximum (1)
    0x95, 0x03,        //     Report Count (3)
    0x75, 0x01,        //     Report Size (1)
    0x81, 0x02,        //     Input (Data,Var,Abs)
    0x95, 0x01,        //     Report Count (1)
    0x75, 0x05,        //     Report Size (5)
    0x81, 0x03,        //     Input (Const,Var,Abs) - padding
    0x05, 0x01,        //     Usage Page (Generic Desktop)
    0x09, 0x30,        //     Usage (X)
    0x09, 0x31,        //     Usage (Y)
    0x09, 0x38,        //     Usage (Wheel)
    0x15, 0x81,        //     Logical Minimum (-127)
    0x25, 0x7F,        //     Logical Maximum (127)
    0x75, 0x08,        //     Report Size (8)
    0x95, 0x03,        //     Report Count (3)
    0x81, 0x06,        //     Input (Data,Var,Rel)
    0xC0,              //   End Collection
    0xC0               // End Collection
};

// Mouse report structure
typedef struct __attribute__((packed)) {
    uint8_t buttons;   // Button mask
    int8_t x;          // X movement
    int8_t y;          // Y movement  
    int8_t wheel;      // Scroll wheel
} mouse_report_t;

static void send_mouse_report(int8_t x, int8_t y, int8_t wheel, uint8_t buttons)
{
    if (tud_hid_ready()) {
        mouse_report_t report = {
            .buttons = buttons,
            .x = x,
            .y = y,
            .wheel = wheel
        };
        tud_hid_report(0, &report, sizeof(report));
        ESP_LOGD(TAG, "Sent mouse report: x=%d, y=%d", x, y);
    }
}

static void jiggle_mouse(void)
{
    // Move cursor in one direction, then back
    // This creates minimal visual disruption
    send_mouse_report(jiggle_direction * JIGGLE_DISTANCE, 0, 0, 0);
    vTaskDelay(pdMS_TO_TICKS(50));
    send_mouse_report(-jiggle_direction * JIGGLE_DISTANCE, 0, 0, 0);
    
    // Alternate direction for next jiggle
    jiggle_direction = -jiggle_direction;
    
    ESP_LOGI(TAG, "Jiggled mouse");
}

static void jiggle_timer_callback(TimerHandle_t timer)
{
    if (jiggler_enabled && tud_mounted()) {
        jiggle_mouse();
    }
}

static void toggle_jiggler(void)
{
    jiggler_enabled = !jiggler_enabled;
    gpio_set_level(LED_GPIO, jiggler_enabled ? 1 : 0);
    ESP_LOGI(TAG, "Mouse jiggler %s", jiggler_enabled ? "ENABLED" : "DISABLED");
}

// Button handling with debounce
static void button_task(void *pvParameters)
{
    bool last_state = true;  // Button is active low, pull-up enabled
    TickType_t last_press = 0;
    const TickType_t debounce_ticks = pdMS_TO_TICKS(200);
    
    while (1) {
        bool current_state = gpio_get_level(BUTTON_GPIO);
        TickType_t now = xTaskGetTickCount();
        
        // Detect falling edge (button pressed) with debounce
        if (!current_state && last_state && (now - last_press) > debounce_ticks) {
            toggle_jiggler();
            last_press = now;
        }
        
        last_state = current_state;
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

static void init_gpio(void)
{
    // Configure LED output
    gpio_config_t led_conf = {
        .pin_bit_mask = (1ULL << LED_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&led_conf);
    gpio_set_level(LED_GPIO, jiggler_enabled ? 1 : 0);
    
    // Configure button input with pull-up
    gpio_config_t btn_conf = {
        .pin_bit_mask = (1ULL << BUTTON_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&btn_conf);
}

void app_main(void)
{
    ESP_LOGI(TAG, "USB Mouse Jiggler Starting");
    ESP_LOGI(TAG, "Jiggle interval: %d ms", JIGGLE_INTERVAL_MS);
    ESP_LOGI(TAG, "Press BOOT button (GPIO%d) to toggle on/off", BUTTON_GPIO);
    
    // Initialize GPIO
    init_gpio();
    
    // Descriptors defined in usb_descriptors.c
    extern tusb_desc_device_t const desc_device;
    extern uint8_t const desc_configuration[];
    extern char const *string_desc_arr[];

    // Initialize TinyUSB with our custom descriptors
    const tinyusb_config_t tusb_cfg = {
        .device_descriptor = &desc_device,
        .string_descriptor = string_desc_arr,
        .string_descriptor_count = 4,
        .external_phy = false,
        .configuration_descriptor = desc_configuration,
    };
    ESP_ERROR_CHECK(tinyusb_driver_install(&tusb_cfg));
    ESP_LOGI(TAG, "USB initialized");
    
    // Create jiggle timer
    jiggle_timer = xTimerCreate(
        "jiggle_timer",
        pdMS_TO_TICKS(JIGGLE_INTERVAL_MS),
        pdTRUE,  // Auto-reload
        NULL,
        jiggle_timer_callback
    );
    
    if (jiggle_timer != NULL) {
        xTimerStart(jiggle_timer, 0);
        ESP_LOGI(TAG, "Jiggle timer started");
    }
    
    // Create button handler task
    xTaskCreate(button_task, "button_task", 2048, NULL, 5, NULL);
    
    ESP_LOGI(TAG, "Mouse Jiggler Ready!");
    
    // Main loop - just monitor status
    while (1) {
        if (tud_mounted()) {
            ESP_LOGD(TAG, "USB mounted, jiggler %s", jiggler_enabled ? "active" : "paused");
        } else {
            ESP_LOGD(TAG, "Waiting for USB host...");
        }
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}

// TinyUSB HID callbacks

// Invoked when received GET_REPORT control request
uint16_t tud_hid_get_report_cb(uint8_t instance, uint8_t report_id, 
                                hid_report_type_t report_type, 
                                uint8_t *buffer, uint16_t reqlen)
{
    (void)instance;
    (void)report_id;
    (void)report_type;
    (void)buffer;
    (void)reqlen;
    return 0;
}

// Invoked when received SET_REPORT control request
void tud_hid_set_report_cb(uint8_t instance, uint8_t report_id,
                           hid_report_type_t report_type,
                           uint8_t const *buffer, uint16_t bufsize)
{
    (void)instance;
    (void)report_id;
    (void)report_type;
    (void)buffer;
    (void)bufsize;
}
