#ifndef I2C_ACCEL_H
#define I2C_ACCEL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Initialize I2C1 with GPIO pins PC1(SDA), PC2(SCL) for LIS2DH12 accelerometer
 */
void i2c_accel_init(void);

/**
 * Read accelerometer data from LIS2DH12 (I2C address 0x19)
 * Reads WHO_AM_I register, enables accelerometer, and displays 10 samples
 */
void i2c_accel_read(void);

#ifdef __cplusplus
}
#endif

#endif // I2C_ACCEL_H

