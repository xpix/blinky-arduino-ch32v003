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
#include "alarm_led.h"
#include "debug.h"

void alarm_led_init(void) {
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    
    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOC, ENABLE);
    
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    
    GPIO_WriteBit(GPIOC, GPIO_Pin_0, Bit_RESET);
}

void alarm_led_on(void) {
    GPIO_WriteBit(GPIOC, GPIO_Pin_0, Bit_SET);
    printf("Alarm LED (PC0) ON\r\n");
}

void alarm_led_off(void) {
    GPIO_WriteBit(GPIOC, GPIO_Pin_0, Bit_RESET);
    printf("Alarm LED (PC0) OFF\r\n");
}

void alarm_led_blink(uint8_t count, uint16_t delay_ms) {
    printf("Alarm LED (PC0) Blinking %d times...\r\n", count);
    for(int i = 0; i < count; i++) {
        GPIO_WriteBit(GPIOC, GPIO_Pin_0, Bit_SET);
        Delay_Ms(delay_ms);
        GPIO_WriteBit(GPIOC, GPIO_Pin_0, Bit_RESET);
        Delay_Ms(delay_ms);
    }
    printf("Alarm LED blink complete!\r\n");
}
