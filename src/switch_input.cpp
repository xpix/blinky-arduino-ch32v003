#include "switch_input.h"
#include <stdio.h>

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

/* Global switch state for debouncing */
static switch_state_t g_switch_state = {0};

/* External function for getting milliseconds (should be defined in main) */
#ifdef __cplusplus
extern "C" {
#endif
    extern void Delay_Ms(uint32_t ms);
#ifdef __cplusplus
}
#endif

/* Dummy function to get tick count - can be improved with a timer ISR */
static volatile uint32_t g_tick_count = 0;

void Tick_Increment(void) {
    g_tick_count++;
}

uint32_t Get_Tick_Ms(void) {
    return g_tick_count;
}

/* -------------------------------------------------------------------------- */
/* Initialize GPIO for switch on PC7 (Input with Pull-Up) */
/* -------------------------------------------------------------------------- */
void Switch_Init(void) {
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    
    /* Enable GPIOC clock */
    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOC, ENABLE);
    
    /* Configure PC7 as input with pull-up */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_7;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;  /* Input with Pull-Up */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    
    /* Initialize state structure */
    g_switch_state.last_read_time = 0;
    
    /* Delay to let pull-up stabilize */
    Delay_Ms(10);
    
    /* Read initial state and set debounced state to match */
    uint8_t initial_state = GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_7);
    g_switch_state.debounced_state = initial_state;
    g_switch_state.raw_state = initial_state;
    g_switch_state.state_changed = 0;
    
    printf("\r\nSwitch initialized on PC7 (Pull-Up)\r\n");
    printf("Initial state: %d (expect 1 if open)\r\n", initial_state);
    if(initial_state == 0) {
        printf("WARNING: PC7 reads LOW! Check:\r\n");
        printf("  - Is pin connected to GND?\r\n");
        printf("  - Is pin used elsewhere?\r\n");
    }
}

/* -------------------------------------------------------------------------- */
/* Read raw switch state (no debouncing)
   PC7 with Pull-Up:
   - 1 = Switch OPEN (no connection, pulled to VCC)
   - 0 = Switch CLOSED (connected to GND)
 */
/* -------------------------------------------------------------------------- */
uint8_t Switch_Read_Raw(void) {
    uint8_t state = GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_7);
    return state;
}

/* -------------------------------------------------------------------------- */
/* Read debounced switch state with state change tracking
   PC7 with Pull-Up:
   - 1 = Switch OPEN (no connection, normal state)
   - 0 = Switch CLOSED (connected to GND, pressed)
 */
/* -------------------------------------------------------------------------- */
uint8_t Switch_Read_Debounced(switch_state_t* state) {
    uint8_t raw_state = Switch_Read_Raw();
    
    if(state == NULL) {
        state = &g_switch_state;
    }
    
    state->raw_state = raw_state;
    state->state_changed = 0;
    
    /* Simple debounce: only update if raw state differs from debounced state */
    if(raw_state != state->debounced_state) {
        state->debounced_state = raw_state;
        state->state_changed = 1;
    }
    
    return state->debounced_state;
}

/* -------------------------------------------------------------------------- */
/* Simple polling test - returns 1 if switch is CLOSED/PRESSED (with debounce)
   Returns: 1 = switch closed (LOW, connected to GND)
            0 = switch open (HIGH, no connection)
 */
/* -------------------------------------------------------------------------- */
uint8_t Switch_Is_Pressed(void) {
    Switch_Read_Debounced(&g_switch_state);
    
    /* Return 1 if closed/pressed (state = 0 with pull-up) */
    return (g_switch_state.debounced_state == 0);
}

/* -------------------------------------------------------------------------- */
/* Reset switch state tracking */
/* -------------------------------------------------------------------------- */
void Switch_Reset_State(switch_state_t* state) {
    if(state == NULL) {
        state = &g_switch_state;
    }
    
    state->last_read_time = g_tick_count;
    state->debounced_state = 0;
    state->raw_state = 0;
    state->state_changed = 0;
}

/* -------------------------------------------------------------------------- */
/* Test function for switch input */
/* -------------------------------------------------------------------------- */
void Switch_Test(void) {
    printf("\r\n");
    printf("========================================\r\n");
    printf("  Switch Input Test (PC7)\r\n");
    printf("========================================\r\n");
    printf("Configuration: PC7 with Pull-Up\r\n");
    printf("  - Switch OPEN   (no connection) = 1\r\n");
    printf("  - Switch CLOSED (to GND)        = 0\r\n");
    printf("Debounce Time: %d ms\r\n", SWITCH_DEBOUNCE_MS);
    printf("Reading switch state for 5 seconds...\r\n");
    printf("Close the switch to see changes\r\n");
    printf("========================================\r\n");
    printf("Time(ms) | Raw | Debounced | Changed | State\r\n");
    printf("---------|-----|-----------|---------|----------\r\n");
    
    switch_state_t test_state = {0};
    uint32_t elapsed_time = 0;
    uint32_t loop_count = 0;
    const uint32_t loop_delay = 100;  /* 100ms per iteration */
    const uint32_t max_iterations = 50;  /* 50 * 100ms = 5000ms */
    
    while(loop_count < max_iterations) {
        uint8_t raw = Switch_Read_Raw();
        uint8_t debounced = Switch_Read_Debounced(&test_state);
        const char* state_str = (debounced == 0) ? "CLOSED" : "OPEN ";
        
        /* Print measurement */
        printf("%7lu  | %3d | %9d | %7s | %s\r\n",
               elapsed_time,
               raw,
               debounced,
               test_state.state_changed ? "YES" : "no",
               state_str);
        
        /* Wait 100ms before next measurement */
        Delay_Ms(loop_delay);
        elapsed_time += loop_delay;
        loop_count++;
    }
    
    printf("========================================\r\n");
    printf("Test complete. Enter command > ");
}
