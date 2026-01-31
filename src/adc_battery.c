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
#include "adc_battery.h"
#include "debug.h"

void adc_battery_read(void) {
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    ADC_InitTypeDef ADC_InitStructure = {0};
    
    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOA, ENABLE);
    RCC_PB2PeriphClockCmd(RCC_PB2Periph_ADC1, ENABLE);
    
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;
    ADC_InitStructure.ADC_ScanConvMode = DISABLE;
    ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;
    ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;
    ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;
    ADC_InitStructure.ADC_NbrOfChannel = 1;
    ADC_Init(ADC1, &ADC_InitStructure);
    
    ADC_RegularChannelConfig(ADC1, ADC_Channel_2, 1, ADC_SampleTime_CyclesMode5);
    
    ADC_Cmd(ADC1, ENABLE);
    Delay_Ms(10);
    
    uint32_t adc_sum = 0;
    for(int i = 0; i < 10; i++) {
        ADC_SoftwareStartConvCmd(ADC1, ENABLE);
        while(!ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC));
        adc_sum += ADC_GetConversionValue(ADC1);
        Delay_Ms(10);
    }
    
    uint16_t adc_value = adc_sum / 10;
    
    uint16_t voltage_mv = (uint32_t)adc_value * 2 * 4900 / 4095;
    uint16_t voltage_int = voltage_mv / 1000;
    uint16_t voltage_dec = voltage_mv % 1000;
    
    printf("\r\nBattery ADC Reading:\r\n");
    printf("  ADC Value: %u (12-bit)\r\n", adc_value);
    printf("  Battery Voltage: %u.%03u V\r\n", voltage_int, voltage_dec);
    printf("Enter command > ");
}
