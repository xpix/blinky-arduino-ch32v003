#ifndef ALARM_LED_H
#define ALARM_LED_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Initialize Alarm LED on PC0
 */
void alarm_led_init(void);

/**
 * Turn Alarm LED ON
 */
void alarm_led_on(void);

/**
 * Turn Alarm LED OFF
 */
void alarm_led_off(void);

/**
 * Blink Alarm LED
 * @param count Number of blinks
 * @param delay_ms Delay in milliseconds for each on/off cycle
 */
void alarm_led_blink(uint8_t count, uint16_t delay_ms);

#ifdef __cplusplus
}
#endif

#endif // ALARM_LED_H
