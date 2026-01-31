#ifndef ADC_BATTERY_H
#define ADC_BATTERY_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Read battery voltage from ADC on PA2 (BATADC)
 * Uses 2x 10k voltage divider
 * Displays ADC raw value and converted voltage
 */
void adc_battery_read(void);

#ifdef __cplusplus
}
#endif

#endif // ADC_BATTERY_H
