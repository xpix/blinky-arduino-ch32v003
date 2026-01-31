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
#include "ws2812c.h"
#include "debug.h"

#define BRIGHTNESS 20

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

void ws2812c_init(void) {
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    
    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOC, ENABLE);
    GPIO_InitStructure.GPIO_Pin = WS2812_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    
    GPIO_WriteBit(GPIOC, WS2812_PIN, Bit_RESET);
    Delay_Ms(100);
}

void ws2812c_set_all(uint8_t r, uint8_t g, uint8_t b, uint8_t brightness) {
    uint8_t r_scaled = scale_brightness(r, brightness);
    uint8_t g_scaled = scale_brightness(g, brightness);
    uint8_t b_scaled = scale_brightness(b, brightness);
    
    for(int i = 0; i < NUM_LEDS; i++) {
        ws2812c_send_color(r_scaled, g_scaled, b_scaled);
    }
    Delay_Us(60);
}

void ws2812c_set_color(uint8_t r, uint8_t g, uint8_t b) {
    ws2812c_set_all(r, g, b, BRIGHTNESS);
}

void ws2812c_set_red(void) {
    printf("\r\nSetting RED (brightness %d)\r\n", BRIGHTNESS);
    ws2812c_set_color(255, 0, 0);
    printf("Enter command > ");
}

void ws2812c_set_yellow(void) {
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

void ws2812c_set_green(void) {
    printf("\r\nSetting GREEN (brightness %d)\r\n", BRIGHTNESS);
    ws2812c_set_color(0, 255, 0);
    printf("Enter command > ");
}

void ws2812c_set_blue(void) {
    printf("\r\nSetting BLUE (brightness %d)\r\n", BRIGHTNESS);
    ws2812c_set_color(0, 0, 255);
    printf("Enter command > ");
}

void ws2812c_set_off(void) {
    printf("\r\nTurning OFF\r\n");
    ws2812c_set_all(0, 0, 0, 255);
    printf("Enter command > ");
}

void ws2812c_test(void) {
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

void ws2812c_running_light(void) {
    printf("\r\nWS2812C Running Light Test (1-8)...\r\n");
    
    // Cycle 1: Yellow running light (1-8)
    printf("  Cycle 1 (Yellow 1-8):\r\n");
    for(int led = 0; led < NUM_LEDS; led++) {
        printf("    LED %d ON\r\n", led + 1);
        
        for(int i = 0; i < NUM_LEDS; i++) {
            if(i == led) {
                uint8_t r_scaled = scale_brightness(255, 200);
                uint8_t g_scaled = scale_brightness(200, 200);
                uint8_t b_scaled = scale_brightness(0, 200);
                ws2812c_send_color(r_scaled, g_scaled, b_scaled);
            } else {
                ws2812c_send_color(0, 0, 0);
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
        printf("    Brake Light ON\r\n");
        for(int i = 0; i < NUM_LEDS; i++) {
            uint8_t r_scaled = scale_brightness(255, 200);
            ws2812c_send_color(r_scaled, 0, 0);
        }
        uint32_t mstatus = __get_MSTATUS();
        __set_MSTATUS(mstatus & ~0x8);
        Delay_Us(60);
        __set_MSTATUS(mstatus);
        
        Delay_Ms(400);
        
        printf("    Brake Light OFF\r\n");
        for(int i = 0; i < NUM_LEDS; i++) {
            ws2812c_send_color(0, 0, 0);
        }
        mstatus = __get_MSTATUS();
        __set_MSTATUS(mstatus & ~0x8);
        Delay_Us(60);
        __set_MSTATUS(mstatus);
        
        Delay_Ms(200);
    }
    
    // Cycle 3: Reverse yellow running light (8-1)
    printf("  Cycle 3 (Yellow 8-1 Reverse):\r\n");
    for(int led = NUM_LEDS - 1; led >= 0; led--) {
        printf("    LED %d ON\r\n", led + 1);
        
        for(int i = 0; i < NUM_LEDS; i++) {
            if(i == led) {
                uint8_t r_scaled = scale_brightness(255, 200);
                uint8_t g_scaled = scale_brightness(200, 200);
                uint8_t b_scaled = scale_brightness(0, 200);
                ws2812c_send_color(r_scaled, g_scaled, b_scaled);
            } else {
                ws2812c_send_color(0, 0, 0);
            }
        }
        uint32_t mstatus = __get_MSTATUS();
        __set_MSTATUS(mstatus & ~0x8);
        Delay_Us(60);
        __set_MSTATUS(mstatus);
        
        Delay_Ms(300);
    }
    
    printf("  All OFF\r\n");
    ws2812c_set_all(0, 0, 0, 255);
    
    printf("Running Light Test Complete!\r\n");
    printf("Enter command > ");
}

void ws2812c_startup_animation(void) {
    printf("Starting MCU - Blue LED animation...\r\n");
    
    // Forward: LED 1-8
    for(int led = 0; led < NUM_LEDS; led++) {
        for(int i = 0; i < NUM_LEDS; i++) {
            if(i == led) {
                uint8_t b_scaled = scale_brightness(255, BRIGHTNESS);
                ws2812c_send_color(0, 0, b_scaled);
            } else {
                ws2812c_send_color(0, 0, 0);
            }
        }
        uint32_t mstatus = __get_MSTATUS();
        __set_MSTATUS(mstatus & ~0x8);
        Delay_Us(60);
        __set_MSTATUS(mstatus);
        
        Delay_Ms(80);
    }
    
    // Reverse: LED 8-1
    for(int led = NUM_LEDS - 1; led >= 0; led--) {
        for(int i = 0; i < NUM_LEDS; i++) {
            if(i == led) {
                uint8_t b_scaled = scale_brightness(255, BRIGHTNESS);
                ws2812c_send_color(0, 0, b_scaled);
            } else {
                ws2812c_send_color(0, 0, 0);
            }
        }
        uint32_t mstatus = __get_MSTATUS();
        __set_MSTATUS(mstatus & ~0x8);
        Delay_Us(60);
        __set_MSTATUS(mstatus);
        
        Delay_Ms(80);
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
