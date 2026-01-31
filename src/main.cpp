/*
 * CH32V006F4P6 WS2812C - With Brightness Control
 * Modular firmware with separate hardware abstraction layers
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

/* Hardware modules */
#include "ws2812c.h"
#include "alarm_led.h"
#include "i2c_accel.h"
#include "adc_battery.h"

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
    printf("  'w' - WS2812C Test (8 LEDs)\r\n");
    printf("  's' - WS2812C Running Light (1-8)\r\n");
    printf("  'a' - Read Battery ADC (PA2)\r\n");
    printf("  'r' - Set RED\r\n");
    printf("  'y' - Set YELLOW (Orange-Yellow)\r\n");
    printf("  'g' - Set GREEN\r\n");
    printf("  'b' - Set BLUE\r\n");
    printf("  'o' - Turn OFF\r\n");
    printf("  'x' - Read Accelerometer (LIS2DH12)\r\n");
    printf("  '1' - Alarm LED (PC0) ON\r\n");
    printf("  '0' - Alarm LED (PC0) OFF\r\n");
    printf("  '2' - Alarm LED (PC0) Blink\r\n");
    printf("========================================\r\n");
    printf("========================================\r\n");
    printf("Enter command > ");
}
/* -------------------------------------------------------------------------- */
/* UI Command Processing */
/* -------------------------------------------------------------------------- */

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
            
        case 'w':
        case 'W':
            ws2812c_test();
            fflush(stdout);
            break;
            
        case 's':
        case 'S':
            ws2812c_running_light();
            fflush(stdout);
            break;
            
        case 'a':
        case 'A':
            adc_battery_read();
            fflush(stdout);
            break;
            
        case 'r':
        case 'R':
            ws2812c_set_red();
            fflush(stdout);
            break;
            
        case 'y':
        case 'Y':
            ws2812c_set_yellow();
            fflush(stdout);
            break;
            
        case 'g':
        case 'G':
            ws2812c_set_green();
            fflush(stdout);
            break;
            
        case 'b':
        case 'B':
            ws2812c_set_blue();
            fflush(stdout);
            break;
            
        case 'o':
        case 'O':
            ws2812c_set_off();
            fflush(stdout);
            break;
            
        case 'x':
        case 'X':
            i2c_accel_read();
            fflush(stdout);
            break;
            
        case '1':
            alarm_led_on();
            printf("Enter command > ");
            fflush(stdout);
            break;
            
        case '0':
            alarm_led_off();
            printf("Enter command > ");
            fflush(stdout);
            break;
            
        case '2':
            alarm_led_blink(5, 300);
            printf("Enter command > ");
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
    
    /* Initialize all hardware modules */
    alarm_led_init();
    i2c_accel_init();
    ws2812c_init();
    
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
    
    ws2812c_startup_animation();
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
