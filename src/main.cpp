/*
 * CH32V006F4P6 WS2812C - With Brightness Control
 */

#if defined(CH32V003)
#include <ch32v00x.h>
#elif defined (CH32V00Xx)
#include <ch32v00X.h>
#elif defined(CH32V10X)
#include <ch32v10x.h>
#elif defined(CH32V20X)
#include <ch32v20x.h>
#elif defined(CH32V30X) || defined(CH32V31X)
#include <ch32v30x.h>
#elif defined (CH32X03X)
#include <ch32x035.h>
#elif defined(CH32L10X)
#include <ch32l103.h>
#endif
#include <stdio.h>
#include "debug.h"
#include "switch_input.h"

/* -------------------------------------------------------------------------- */
/* BRIGHTNESS SETTING (0-255) */
/* -------------------------------------------------------------------------- */
#define BRIGHTNESS 20   // Standard brightness (20 = approx 8% of max)
                        // Values: 10=very dark, 20=comfortable, 50=medium, 255=maximum
/* -------------------------------------------------------------------------- */

void show_chip_info(void) {
    printf("\r\n");
    printf("========================================\r\n");
    printf("  Chip Information\r\n");
    printf("========================================\r\n");
    printf("SystemClk: %u Hz\r\n", (unsigned)SystemCoreClock);
    #if defined(CH32V30X)
    printf("ChipID: %08x\r\n", (unsigned)DBGMCU_GetCHIPID());
    #else
    printf("DeviceID: %08x\r\n", (unsigned)DBGMCU_GetDEVID());
    #endif
    printf("========================================\r\n");
    printf("\r\n");
}

void show_menu(void) {
    printf("\r\n");
    printf("========================================\r\n");
    printf("  CH32V006 Serial Console\r\n");
    printf("========================================\r\n");
    printf("Available Commands:\r\n");
    printf("  'i' - Show Chip Information\r\n");
    printf("  'h' - Show this Help Menu\r\n");
    printf("  'l' - Blink LED on PC1 (5 times)\r\n");
    printf("  'w' - WS2812C Test (8 LEDs)\r\n");
    printf("  's' - WS2812C Running Light (1-8)\r\n");
    printf("  'a' - Read Battery ADC (PA2)\r\n");
    printf("  'r' - Set RED\r\n");
    printf("  'y' - Set YELLOW (Orange-Yellow)\r\n");
    printf("  'g' - Set GREEN\r\n");
    printf("  'b' - Set BLUE\r\n");
    printf("  'o' - Turn OFF\r\n");
    printf("  'x' - Read Accelerometer (LIS2DH12)\r\n");
    printf("  'c' - Switch Test (PC7)\r\n");
    printf("========================================\r\n");
    printf("Current Brightness: %d/255\r\n", BRIGHTNESS);
    printf("Note: Switch on PC7 with Pull-Up\r\n");
    printf("========================================\r\n");
    printf("Enter command > ");
}

/* -------------------------------------------------------------------------- */
/* I2C AND LIS2DH12TR ACCELEROMETER */
/* -------------------------------------------------------------------------- */
#define LIS2DH12_I2C_ADDR       0x19  // I2C address (SDO=VCC)
#define LIS2DH12_WHO_AM_I       0x0F
#define LIS2DH12_CTRL_REG1      0x20
#define LIS2DH12_OUT_X_L        0x28
#define LIS2DH12_OUT_X_H        0x29
#define LIS2DH12_OUT_Y_L        0x2A
#define LIS2DH12_OUT_Y_H        0x2B
#define LIS2DH12_OUT_Z_L        0x2C
#define LIS2DH12_OUT_Z_H        0x2D

/* I2C write single byte with timeout */
static uint8_t I2C_WriteByte(uint8_t addr, uint8_t reg, uint8_t data) {
    uint32_t timeout = 10000;
    
    I2C_GenerateSTART(I2C1, ENABLE);
    while(!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_MODE_SELECT) && timeout--);
    if(timeout == 0) { printf("ERROR: I2C START failed\r\n"); return 0; }
    
    timeout = 10000;
    I2C_Send7bitAddress(I2C1, addr << 1, I2C_Direction_Transmitter);
    while(!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED) && timeout--);
    if(timeout == 0) { printf("ERROR: I2C Address NACK\r\n"); I2C_GenerateSTOP(I2C1, ENABLE); return 0; }
    
    timeout = 10000;
    I2C_SendData(I2C1, reg);
    while(!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_BYTE_TRANSMITTED) && timeout--);
    if(timeout == 0) { printf("ERROR: I2C Reg write failed\r\n"); I2C_GenerateSTOP(I2C1, ENABLE); return 0; }
    
    timeout = 10000;
    I2C_SendData(I2C1, data);
    while(!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_BYTE_TRANSMITTED) && timeout--);
    if(timeout == 0) { printf("ERROR: I2C Data write failed\r\n"); I2C_GenerateSTOP(I2C1, ENABLE); return 0; }
    
    I2C_GenerateSTOP(I2C1, ENABLE);
    while(I2C1->CTLR1 & I2C_CTLR1_STOP);
    
    return 1;
}

/* I2C read single byte with timeout */
static uint8_t I2C_ReadByte(uint8_t addr, uint8_t reg, uint8_t* pdata) {
    uint32_t timeout = 10000;
    uint8_t data = 0;
    
    I2C_GenerateSTART(I2C1, ENABLE);
    while(!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_MODE_SELECT) && timeout--);
    if(timeout == 0) { printf("ERROR: I2C START failed\r\n"); return 0; }
    
    timeout = 10000;
    I2C_Send7bitAddress(I2C1, addr << 1, I2C_Direction_Transmitter);
    while(!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED) && timeout--);
    if(timeout == 0) { printf("ERROR: I2C Address NACK (write)\r\n"); I2C_GenerateSTOP(I2C1, ENABLE); return 0; }
    
    timeout = 10000;
    I2C_SendData(I2C1, reg);
    while(!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_BYTE_TRANSMITTED) && timeout--);
    if(timeout == 0) { printf("ERROR: I2C Reg read failed\r\n"); I2C_GenerateSTOP(I2C1, ENABLE); return 0; }
    
    I2C_GenerateSTART(I2C1, ENABLE);
    timeout = 10000;
    while(!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_MODE_SELECT) && timeout--);
    if(timeout == 0) { printf("ERROR: I2C RESTART failed\r\n"); return 0; }
    
    timeout = 10000;
    I2C_Send7bitAddress(I2C1, addr << 1, I2C_Direction_Receiver);
    while(!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_RECEIVER_MODE_SELECTED) && timeout--);
    if(timeout == 0) { printf("ERROR: I2C Address NACK (read)\r\n"); I2C_GenerateSTOP(I2C1, ENABLE); return 0; }
    
    I2C_AcknowledgeConfig(I2C1, DISABLE);
    timeout = 10000;
    while(!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_BYTE_RECEIVED) && timeout--);
    if(timeout == 0) { printf("ERROR: I2C Data read failed\r\n"); I2C_GenerateSTOP(I2C1, ENABLE); return 0; }
    
    data = I2C_ReceiveData(I2C1);
    I2C_GenerateSTOP(I2C1, ENABLE);
    while(I2C1->CTLR1 & I2C_CTLR1_STOP);
    
    I2C_AcknowledgeConfig(I2C1, ENABLE);
    *pdata = data;
    return 1;
}

/* I2C initialization - PC1(SDA), PC2(SCL) */
void I2C_Init_Custom(void) {
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    I2C_InitTypeDef I2C_InitStructure = {0};
    
    // Enable I2C and GPIO clocks
    RCC_PB1PeriphClockCmd(RCC_PB1Periph_I2C1, ENABLE);
    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOC, ENABLE);
    
    // Configure GPIO pins for I2C (open-drain)
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1 | GPIO_Pin_2;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_OD;  // Alternate function, Open-Drain
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    
    // I2C1 configuration
    I2C_InitStructure.I2C_Mode = I2C_Mode_I2C;
    I2C_InitStructure.I2C_DutyCycle = I2C_DutyCycle_2;
    I2C_InitStructure.I2C_ClockSpeed = 100000;  // 100 kHz
    I2C_InitStructure.I2C_OwnAddress1 = 0x00;
    I2C_InitStructure.I2C_Ack = I2C_Ack_Enable;
    I2C_Init(I2C1, &I2C_InitStructure);
    
    // Enable I2C
    I2C_Cmd(I2C1, ENABLE);
    Delay_Ms(100);
}

/* Read accelerometer data from LIS2DH12 */
void read_accelerometer(void) {
    uint8_t data = 0;
    
    printf("\r\nLIS2DH12 Accelerometer Test\r\n");
    printf("========================================\r\n");
    printf("I2C Address: 0x%02X (0x19 - SDO=VCC)\r\n", LIS2DH12_I2C_ADDR);
    printf("Scanning I2C bus...\r\n");
    
    // Check WHO_AM_I register
    printf("Reading WHO_AM_I register...\r\n");
    if(I2C_ReadByte(LIS2DH12_I2C_ADDR, LIS2DH12_WHO_AM_I, &data)) {
        printf("WHO_AM_I Register: 0x%02X (expect 0x33)\r\n", data);
        
        if(data != 0x33) {
            printf("WARNING: WHO_AM_I mismatch! Check I2C connection.\r\n");
            printf("Enter command > ");
            return;
        }
    } else {
        printf("ERROR: Cannot read WHO_AM_I (I2C timeout)\r\n");
        printf("Check I2C wiring (PC1=SDA, PC2=SCL) and pull-ups\r\n");
        printf("Enter command > ");
        return;
    }
    
    // Enable accelerometer: 100Hz, normal mode, all axes
    printf("Enabling accelerometer at 100Hz...\r\n");
    if(!I2C_WriteByte(LIS2DH12_I2C_ADDR, LIS2DH12_CTRL_REG1, 0x57)) {
        printf("ERROR: Cannot write CTRL_REG1\r\n");
        printf("Enter command > ");
        return;
    }
    Delay_Ms(100);
    
    printf("Reading 10 samples...\r\n");
    printf("----------------------------------------\r\n");
    
    // Read accelerometer data multiple times
    for(int reading = 0; reading < 10; reading++) {
        uint8_t x_l, x_h, y_l, y_h, z_l, z_h;
        
        if(!I2C_ReadByte(LIS2DH12_I2C_ADDR, LIS2DH12_OUT_X_L, &x_l)) { 
            printf("ERROR: Failed to read X_L\r\n"); 
            break; 
        }
        if(!I2C_ReadByte(LIS2DH12_I2C_ADDR, LIS2DH12_OUT_X_H, &x_h)) { 
            printf("ERROR: Failed to read X_H\r\n"); 
            break; 
        }
        if(!I2C_ReadByte(LIS2DH12_I2C_ADDR, LIS2DH12_OUT_Y_L, &y_l)) { 
            printf("ERROR: Failed to read Y_L\r\n"); 
            break; 
        }
        if(!I2C_ReadByte(LIS2DH12_I2C_ADDR, LIS2DH12_OUT_Y_H, &y_h)) { 
            printf("ERROR: Failed to read Y_H\r\n"); 
            break; 
        }
        if(!I2C_ReadByte(LIS2DH12_I2C_ADDR, LIS2DH12_OUT_Z_L, &z_l)) { 
            printf("ERROR: Failed to read Z_L\r\n"); 
            break; 
        }
        if(!I2C_ReadByte(LIS2DH12_I2C_ADDR, LIS2DH12_OUT_Z_H, &z_h)) { 
            printf("ERROR: Failed to read Z_H\r\n"); 
            break; 
        }
        
        // Combine bytes into 16-bit values (2's complement)
        int16_t accel_x = ((int16_t)x_h << 8) | x_l;
        int16_t accel_y = ((int16_t)y_h << 8) | y_l;
        int16_t accel_z = ((int16_t)z_h << 8) | z_l;
        
        // Scale to mg (±2g range, 1 LSB = 1 mg in 8-bit mode)
        printf("[%2d] X: %6d  Y: %6d  Z: %6d mg\r\n", reading+1, accel_x>>4, accel_y>>4, accel_z>>4);
        Delay_Ms(200);
    }
    
    printf("========================================\r\n");
    printf("Test Complete!\r\n");
    printf("Enter command > ");
}

void test_led(void) {
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    
    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOC, ENABLE);
    
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    
    printf("\r\nLED Test: Blinking PC1 5 times...\r\n");
    
    for(int i = 0; i < 5; i++) {
        GPIO_WriteBit(GPIOC, GPIO_Pin_1, Bit_SET);
        printf("  [%d] LED ON\r\n", i+1);
        Delay_Ms(500);
        
        GPIO_WriteBit(GPIOC, GPIO_Pin_1, Bit_RESET);
        printf("  [%d] LED OFF\r\n", i+1);
        Delay_Ms(500);
    }
    
    printf("LED Test Complete!\r\n");
    printf("Enter command > ");
}

/* ADC Battery voltage reading - PA2 (BATADC) with 2x 10k voltage divider */
void read_battery_adc(void) {
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    ADC_InitTypeDef ADC_InitStructure = {0};
    
    // Enable GPIO and ADC clock
    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOA, ENABLE);
    RCC_PB2PeriphClockCmd(RCC_PB2Periph_ADC1, ENABLE);
    
    // Configure PA2 as analog input
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    // ADC configuration
    ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;
    ADC_InitStructure.ADC_ScanConvMode = DISABLE;
    ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;
    ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;
    ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;
    ADC_InitStructure.ADC_NbrOfChannel = 1;
    ADC_Init(ADC1, &ADC_InitStructure);
    
    // Configure regular channel (CH2 for PA2)
    ADC_RegularChannelConfig(ADC1, ADC_Channel_2, 1, ADC_SampleTime_CyclesMode5);
    
    // Enable ADC
    ADC_Cmd(ADC1, ENABLE);
    Delay_Ms(10);
    
    // Read ADC multiple times and average
    uint32_t adc_sum = 0;
    for(int i = 0; i < 10; i++) {
        ADC_SoftwareStartConvCmd(ADC1, ENABLE);
        while(!ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC));
        adc_sum += ADC_GetConversionValue(ADC1);
        Delay_Ms(10);
    }
    
    uint16_t adc_value = adc_sum / 10;
    
    // Convert to voltage: 
    // ADC is 12-bit (0-4095 for 0-Vref)
    // Voltage divider 2x 10k means: V_actual = V_adc * 2 * (Vref / 4095)
    // Calibrated Vref_mV = 4900 (measured: BAT 3.3V = ADC 1377)
    // Using integer math: mV = (adc_value * 2 * Vref_mV / 4095)
    uint16_t voltage_mv = (uint32_t)adc_value * 2 * 4900 / 4095;
    uint16_t voltage_int = voltage_mv / 1000;
    uint16_t voltage_dec = voltage_mv % 1000;
    
    printf("\r\nBattery ADC Reading:\r\n");
    printf("  ADC Value: %u (12-bit)\r\n", adc_value);
    printf("  Battery Voltage: %u.%03u V\r\n", voltage_int, voltage_dec);
    printf("Enter command > ");
}

/* -------------------------------------------------------------------------- */
/* WS2812C Driver */
/* -------------------------------------------------------------------------- */

#define WS2812_PORT   GPIOC
#define WS2812_PIN    GPIO_Pin_6
#define NUM_LEDS      8

__attribute__((optimize("O0")))
static void ws2812c_send_byte(uint8_t byte) {
    volatile uint32_t *bshr = (volatile uint32_t *)(&(GPIOC->BSHR));
    volatile uint32_t *bcr = (volatile uint32_t *)(&(GPIOC->BCR));
    
    for(int8_t i = 7; i >= 0; i--) {
        if(byte & (1 << i)) {
            *bshr = (uint32_t)WS2812_PIN;
            __asm__ volatile (
                "nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t"
                "nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t"
                "nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t"
                "nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t"
                "nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t"
                ::: "memory"
            );
            *bcr = (uint32_t)WS2812_PIN;
            __asm__ volatile (
                "nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t"
                ::: "memory"
            );
        } else {
            *bshr = (uint32_t)WS2812_PIN;
            __asm__ volatile (
                "nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t"
                ::: "memory"
            );
            *bcr = (uint32_t)WS2812_PIN;
            __asm__ volatile (
                "nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t"
                "nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t"
                "nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t"
                "nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t"
                "nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t"
                ::: "memory"
            );
        }
    }
}

/* Skaliert Farbe mit Helligkeit (0-255) */
static uint8_t scale_brightness(uint8_t color, uint8_t brightness) {
    return (uint16_t)color * brightness / 255;
}

static void ws2812c_send_color(uint8_t r, uint8_t g, uint8_t b) {
    uint32_t mstatus = __get_MSTATUS();
    __disable_irq();
    
    ws2812c_send_byte(g);
    ws2812c_send_byte(r);
    ws2812c_send_byte(b);
    
    __set_MSTATUS(mstatus);
}

/* Sets all LEDs with brightness adjustment */
static void ws2812c_set_all(uint8_t r, uint8_t g, uint8_t b, uint8_t brightness) {
    uint8_t r_scaled = scale_brightness(r, brightness);
    uint8_t g_scaled = scale_brightness(g, brightness);
    uint8_t b_scaled = scale_brightness(b, brightness);
    
    for(int i = 0; i < NUM_LEDS; i++) {
        ws2812c_send_color(r_scaled, g_scaled, b_scaled);
    }
    Delay_Us(60);
}

/* Simple set function without brightness parameter (uses BRIGHTNESS) */
static void ws2812c_set_color(uint8_t r, uint8_t g, uint8_t b) {
    ws2812c_set_all(r, g, b, BRIGHTNESS);
}

void test_ws2812c(void) {
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    
    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOC, ENABLE);
    
    GPIO_InitStructure.GPIO_Pin = WS2812_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    
    GPIO_WriteBit(GPIOC, WS2812_PIN, Bit_RESET);
    Delay_Ms(100);
    
    printf("\r\n========================================\r\n");
    printf("WS2812C Test - CH32V006F4P6\r\n");
    printf("Pin: PC6, LEDs: 8\r\n");
    printf("Brightness: %d/255\r\n", BRIGHTNESS);
    printf("========================================\r\n");
    
    printf("[1] RED\r\n");
    ws2812c_set_color(255, 0, 0);
    Delay_Ms(1200);
    
    printf("[2] GREEN\r\n");
    ws2812c_set_color(0, 255, 0);
    Delay_Ms(1200);
    
    printf("[3] BLUE\r\n");
    ws2812c_set_color(0, 0, 255);
    Delay_Ms(1200);
    
    printf("[4] YELLOW\r\n");
    ws2812c_set_color(255, 255, 0);
    Delay_Ms(1200);
    
    printf("[5] CYAN\r\n");
    ws2812c_set_color(0, 255, 255);
    Delay_Ms(1200);
    
    printf("[6] MAGENTA\r\n");
    ws2812c_set_color(255, 0, 255);
    Delay_Ms(1200);
    
    printf("[7] WHITE\r\n");
    ws2812c_set_color(255, 255, 255);
    Delay_Ms(1200);
    
    printf("[8] Rainbow\r\n");
    uint8_t rainbow[][3] = {
        {255, 0, 0},
        {255, 127, 0},
        {255, 255, 0},
        {0, 255, 0},
        {0, 255, 255},
        {0, 0, 255},
        {127, 0, 255},
        {255, 0, 127}
    };
    
    uint32_t mstatus = __get_MSTATUS();
    __disable_irq();
    for(int i = 0; i < NUM_LEDS; i++) {
        uint8_t r = scale_brightness(rainbow[i][0], BRIGHTNESS);
        uint8_t g = scale_brightness(rainbow[i][1], BRIGHTNESS);
        uint8_t b = scale_brightness(rainbow[i][2], BRIGHTNESS);
        ws2812c_send_byte(g);
        ws2812c_send_byte(r);
        ws2812c_send_byte(b);
    }
    __set_MSTATUS(mstatus);
    Delay_Us(60);
    Delay_Ms(3000);
    
    printf("[9] OFF\r\n");
    ws2812c_set_all(0, 0, 0, 255);
    
    printf("========================================\r\n");
    printf("Test Complete!\r\n");
    printf("Enter command > ");
}

/* Running Light Test - LEDs light up in sequence 1-8 */
void test_ws2812c_running_light(void) {
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    
    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOC, ENABLE);
    GPIO_InitStructure.GPIO_Pin = WS2812_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    
    printf("\r\nWS2812C Running Light Test (1-8)...\r\n");
    
    // Cycle 1: Yellow running light (1-8)
    printf("  Cycle 1 (Yellow 1-8):\r\n");
    for(int led = 0; led < NUM_LEDS; led++) {
        printf("    LED %d ON\r\n", led + 1);
        
        for(int i = 0; i < NUM_LEDS; i++) {
            if(i == led) {
                uint8_t r_scaled = scale_brightness(255, 200);  // Orange-Yellow
                uint8_t g_scaled = scale_brightness(200, 200);
                uint8_t b_scaled = scale_brightness(0, 200);
                ws2812c_send_color(r_scaled, g_scaled, b_scaled);  // Orange-Yellow LED
            } else {
                ws2812c_send_color(0, 0, 0);  // Off
            }
        }
        uint32_t mstatus = __get_MSTATUS();
        __set_MSTATUS(mstatus & ~0x8);
        Delay_Us(60);
        __set_MSTATUS(mstatus);
        
        Delay_Ms(300);
    }
    
    // Cycle 2: Brake light effect - Red blinking
    printf("  Cycle 2 (Red Brake Light - Blinking):\r\n");
    for(int blink = 0; blink < 8; blink++) {
        // All LEDs bright red (on)
        printf("    Brake Light ON\r\n");
        for(int i = 0; i < NUM_LEDS; i++) {
            uint8_t r_scaled = scale_brightness(255, 200);  // Brighter red
            ws2812c_send_color(r_scaled, 0, 0);
        }
        uint32_t mstatus = __get_MSTATUS();
        __set_MSTATUS(mstatus & ~0x8);
        Delay_Us(60);
        __set_MSTATUS(mstatus);
        
        Delay_Ms(400);  // On for 400ms
        
        // All LEDs off
        printf("    Brake Light OFF\r\n");
        for(int i = 0; i < NUM_LEDS; i++) {
            ws2812c_send_color(0, 0, 0);
        }
        mstatus = __get_MSTATUS();
        __set_MSTATUS(mstatus & ~0x8);
        Delay_Us(60);
        __set_MSTATUS(mstatus);
        
        Delay_Ms(200);  // Off for 200ms
    }
    
    // Cycle 3: Reverse yellow running light (8-1)
    printf("  Cycle 3 (Yellow 8-1 Reverse):\r\n");
    for(int led = NUM_LEDS - 1; led >= 0; led--) {
        printf("    LED %d ON\r\n", led + 1);
        
        for(int i = 0; i < NUM_LEDS; i++) {
            if(i == led) {
                uint8_t r_scaled = scale_brightness(255, 200);  // Orange-Yellow
                uint8_t g_scaled = scale_brightness(200, 200);
                uint8_t b_scaled = scale_brightness(0, 200);
                ws2812c_send_color(r_scaled, g_scaled, b_scaled);  // Orange-Yellow LED
            } else {
                ws2812c_send_color(0, 0, 0);  // Off
            }
        }
        uint32_t mstatus = __get_MSTATUS();
        __set_MSTATUS(mstatus & ~0x8);
        Delay_Us(60);
        __set_MSTATUS(mstatus);
        
        Delay_Ms(300);
    }
    
    // All off
    printf("  All OFF\r\n");
    ws2812c_set_all(0, 0, 0, 255);
    
    printf("Running Light Test Complete!\r\n");
    printf("Enter command > ");
}

/* Schnell-Befehle für Farben */
void set_red(void) {
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOC, ENABLE);
    GPIO_InitStructure.GPIO_Pin = WS2812_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    
    printf("\r\nSetting RED (brightness %d)\r\n", BRIGHTNESS);
    ws2812c_set_color(255, 0, 0);
    printf("Enter command > ");
}

void set_yellow(void) {
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOC, ENABLE);
    GPIO_InitStructure.GPIO_Pin = WS2812_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    
    printf("\r\nSetting YELLOW (Orange-Yellow, brightness %d)\r\n", BRIGHTNESS);
    uint8_t r_scaled = scale_brightness(255, BRIGHTNESS);
    uint8_t g_scaled = scale_brightness(200, BRIGHTNESS);
    uint8_t b_scaled = scale_brightness(0, BRIGHTNESS);
    
    for(int i = 0; i < NUM_LEDS; i++) {
        ws2812c_send_color(r_scaled, g_scaled, b_scaled);
    }
    uint32_t mstatus = __get_MSTATUS();
    __set_MSTATUS(mstatus & ~0x8);
    Delay_Us(60);
    __set_MSTATUS(mstatus);
    
    printf("Enter command > ");
}

void set_green(void) {
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOC, ENABLE);
    GPIO_InitStructure.GPIO_Pin = WS2812_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    
    printf("\r\nSetting GREEN (brightness %d)\r\n", BRIGHTNESS);
    ws2812c_set_color(0, 255, 0);
    printf("Enter command > ");
}

void set_blue(void) {
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOC, ENABLE);
    GPIO_InitStructure.GPIO_Pin = WS2812_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    
    printf("\r\nSetting BLUE (brightness %d)\r\n", BRIGHTNESS);
    ws2812c_set_color(0, 0, 255);
    printf("Enter command > ");
}

void set_off(void) {
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOC, ENABLE);
    GPIO_InitStructure.GPIO_Pin = WS2812_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    
    printf("\r\nTurning OFF\r\n");
    ws2812c_set_all(0, 0, 0, 255);
    printf("Enter command > ");
}

/* Startup animation - Blue running light (1-8-1) to indicate MCU is running */
void startup_animation(void) {
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    
    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOC, ENABLE);
    GPIO_InitStructure.GPIO_Pin = WS2812_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    
    printf("Starting MCU - Blue LED animation...\r\n");
    
    // Forward: LED 1-8
    for(int led = 0; led < NUM_LEDS; led++) {
        for(int i = 0; i < NUM_LEDS; i++) {
            if(i == led) {
                uint8_t b_scaled = scale_brightness(255, BRIGHTNESS);
                ws2812c_send_color(0, 0, b_scaled);  // Blue
            } else {
                ws2812c_send_color(0, 0, 0);  // Off
            }
        }
        uint32_t mstatus = __get_MSTATUS();
        __set_MSTATUS(mstatus & ~0x8);
        Delay_Us(60);
        __set_MSTATUS(mstatus);
        
        Delay_Ms(80);  // Fast movement
    }
    
    // Reverse: LED 8-1
    for(int led = NUM_LEDS - 1; led >= 0; led--) {
        for(int i = 0; i < NUM_LEDS; i++) {
            if(i == led) {
                uint8_t b_scaled = scale_brightness(255, BRIGHTNESS);
                ws2812c_send_color(0, 0, b_scaled);  // Blue
            } else {
                ws2812c_send_color(0, 0, 0);  // Off
            }
        }
        uint32_t mstatus = __get_MSTATUS();
        __set_MSTATUS(mstatus & ~0x8);
        Delay_Us(60);
        __set_MSTATUS(mstatus);
        
        Delay_Ms(80);  // Fast movement
    }
    
    // All off
    for(int i = 0; i < NUM_LEDS; i++) {
        ws2812c_send_color(0, 0, 0);
    }
    uint32_t mstatus = __get_MSTATUS();
    __set_MSTATUS(mstatus & ~0x8);
    Delay_Us(60);
    __set_MSTATUS(mstatus);
}

/* -------------------------------------------------------------------------- */

void process_command(char cmd) {
    switch(cmd) {
        case 'i':
        case 'I':
            show_chip_info();
            printf("Enter command > ");
            fflush(stdout);
            break;
            
        case 'h':
        case 'H':
        case '?':
            show_menu();
            fflush(stdout);
            break;
            
        case 'l':
        case 'L':
            test_led();
            fflush(stdout);
            break;
            
        case 'w':
        case 'W':
            test_ws2812c();
            fflush(stdout);
            break;
            
        case 's':
        case 'S':
            test_ws2812c_running_light();
            fflush(stdout);
            break;
            
        case 'a':
        case 'A':
            read_battery_adc();
            fflush(stdout);
            break;
            
        case 'r':
        case 'R':
            set_red();
            fflush(stdout);
            break;
            
        case 'y':
        case 'Y':
            set_yellow();
            fflush(stdout);
            break;
            
        case 'g':
        case 'G':
            set_green();
            fflush(stdout);
            break;
            
        case 'b':
        case 'B':
            set_blue();
            fflush(stdout);
            break;
            
        case 'o':
        case 'O':
            set_off();
            fflush(stdout);
            break;
            
        case 'x':
        case 'X':
            read_accelerometer();
            fflush(stdout);
            break;
            
        case 'c':
        case 'C':
            Switch_Test();
            fflush(stdout);
            break;
            
        default:
            if(cmd >= 0x20 && cmd < 0x7F) {
                printf("Unknown command. Type 'h' for help.\r\n");
                printf("Enter command > ");
                fflush(stdout);
            }
            break;
    }
}

void USART_Full_Init(uint32_t baudrate) {
    GPIO_InitTypeDef  GPIO_InitStructure = {0};
    USART_InitTypeDef USART_InitStructure = {0};

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOD | RCC_PB2Periph_USART1, ENABLE);

    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_5;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_Init(GPIOD, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOD, &GPIO_InitStructure);

    USART_InitStructure.USART_BaudRate = baudrate;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;

    USART_Init(USART1, &USART_InitStructure);
    USART_Cmd(USART1, ENABLE);
}

int main(void) {
    #ifdef NVIC_PriorityGroup_2
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    #else
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_1);
    #endif
    
    SystemCoreClockUpdate();
    Delay_Init();
    USART_Full_Init(115200);
    I2C_Init_Custom();  // Initialize I2C for accelerometer
    Switch_Init();      // Initialize Switch on PC3
    Delay_Ms(1000);
    
    printf("\r\n\r\n");
    printf("========================================\r\n");
    printf("CH32V006F4P6 Console\r\n");
    printf("SystemClk: %u Hz\r\n", (unsigned)SystemCoreClock);
    #if defined(CH32V30X)
    printf("ChipID: %08x\r\n", (unsigned)DBGMCU_GetCHIPID());
    #else
    printf("DeviceID: %08x\r\n", (unsigned)DBGMCU_GetDEVID());
    #endif
    printf("========================================\r\n");
    
    startup_animation();
    Delay_Ms(500);
    
    show_menu();
    
    while(1) {
        if(USART_GetFlagStatus(USART1, USART_FLAG_RXNE) != RESET) {
            uint16_t c = USART_ReceiveData(USART1);
            
            if(c >= 32 && c < 127) {
                printf("%c\r\n", (char)c);
                process_command((char)c);
            }
        }
        Delay_Ms(10);
    }
}

void NMI_Handler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void NMI_Handler(void) {}

void HardFault_Handler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void HardFault_Handler(void) {
    while(1) {}
}
