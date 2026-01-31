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
#include "i2c_accel.h"
#include "debug.h"

#define LIS2DH12_I2C_ADDR       0x19
#define LIS2DH12_WHO_AM_I       0x0F
#define LIS2DH12_CTRL_REG1      0x20
#define LIS2DH12_OUT_X_L        0x28
#define LIS2DH12_OUT_X_H        0x29
#define LIS2DH12_OUT_Y_L        0x2A
#define LIS2DH12_OUT_Y_H        0x2B
#define LIS2DH12_OUT_Z_L        0x2C
#define LIS2DH12_OUT_Z_H        0x2D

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

void i2c_accel_init(void) {
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    I2C_InitTypeDef I2C_InitStructure = {0};
    
    RCC_PB1PeriphClockCmd(RCC_PB1Periph_I2C1, ENABLE);
    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOC, ENABLE);
    
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1 | GPIO_Pin_2;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_OD;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    
    I2C_InitStructure.I2C_Mode = I2C_Mode_I2C;
    I2C_InitStructure.I2C_DutyCycle = I2C_DutyCycle_2;
    I2C_InitStructure.I2C_ClockSpeed = 100000;
    I2C_InitStructure.I2C_OwnAddress1 = 0x00;
    I2C_InitStructure.I2C_Ack = I2C_Ack_Enable;
    I2C_Init(I2C1, &I2C_InitStructure);
    
    I2C_Cmd(I2C1, ENABLE);
    Delay_Ms(100);
}

void i2c_accel_read(void) {
    uint8_t data = 0;
    
    printf("\r\nLIS2DH12 Accelerometer Test\r\n");
    printf("========================================\r\n");
    printf("I2C Address: 0x%02X (0x19 - SDO=VCC)\r\n", LIS2DH12_I2C_ADDR);
    printf("Scanning I2C bus...\r\n");
    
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
    
    printf("Enabling accelerometer at 100Hz...\r\n");
    if(!I2C_WriteByte(LIS2DH12_I2C_ADDR, LIS2DH12_CTRL_REG1, 0x57)) {
        printf("ERROR: Cannot write CTRL_REG1\r\n");
        printf("Enter command > ");
        return;
    }
    Delay_Ms(100);
    
    printf("Reading 10 samples...\r\n");
    printf("----------------------------------------\r\n");
    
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
        
        int16_t accel_x = ((int16_t)x_h << 8) | x_l;
        int16_t accel_y = ((int16_t)y_h << 8) | y_l;
        int16_t accel_z = ((int16_t)z_h << 8) | z_l;
        
        printf("[%2d] X: %6d  Y: %6d  Z: %6d mg\r\n", reading+1, accel_x>>4, accel_y>>4, accel_z>>4);
        Delay_Ms(200);
    }
    
    printf("========================================\r\n");
    printf("Test Complete!\r\n");
    printf("Enter command > ");
}
