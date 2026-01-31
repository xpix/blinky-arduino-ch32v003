#ifndef WS2812C_H
#define WS2812C_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define WS2812_PORT   GPIOC
#define WS2812_PIN    GPIO_Pin_6
#define NUM_LEDS      8

/**
 * Initialize WS2812C LED strip on PC6
 */
void ws2812c_init(void);

/**
 * Set a specific color for all LEDs with brightness adjustment
 * @param r Red component (0-255)
 * @param g Green component (0-255)
 * @param b Blue component (0-255)
 * @param brightness Brightness level (0-255)
 */
void ws2812c_set_all(uint8_t r, uint8_t g, uint8_t b, uint8_t brightness);

/**
 * Set a specific color for all LEDs (uses default BRIGHTNESS)
 * @param r Red component (0-255)
 * @param g Green component (0-255)
 * @param b Blue component (0-255)
 */
void ws2812c_set_color(uint8_t r, uint8_t g, uint8_t b);

/**
 * Test all color modes (RED, GREEN, BLUE, YELLOW, CYAN, MAGENTA, WHITE, Rainbow)
 */
void ws2812c_test(void);

/**
 * Running light test with color sequences (Yellow 1-8, Brake light, Reverse)
 */
void ws2812c_running_light(void);

/**
 * Startup animation - Blue running light (1-8-1)
 */
void ws2812c_startup_animation(void);

/**
 * Set all LEDs to RED
 */
void ws2812c_set_red(void);

/**
 * Set all LEDs to YELLOW (Orange-Yellow)
 */
void ws2812c_set_yellow(void);

/**
 * Set all LEDs to GREEN
 */
void ws2812c_set_green(void);

/**
 * Set all LEDs to BLUE
 */
void ws2812c_set_blue(void);

/**
 * Turn all LEDs OFF
 */
void ws2812c_set_off(void);

/**
 * Startup animation for WS2812C (blue running light)
 */
void ws2812c_startup_animation(void);

#ifdef __cplusplus
}
#endif

#endif // WS2812C_H
