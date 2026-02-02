#ifndef SWITCH_INPUT_H
#define SWITCH_INPUT_H

#include <stdint.h>

/* -------------------------------------------------------------------------- */
/* SWITCH INPUT LIBRARY FOR PC7 */
/* -------------------------------------------------------------------------- */

/* Switch debounce time in milliseconds */
#define SWITCH_DEBOUNCE_MS  20

/* Switch read modes */
typedef enum {
    SWITCH_MODE_POLL,       /* Poll-based reading */
    SWITCH_MODE_DEBOUNCED   /* Debounced reading with state tracking */
} switch_mode_t;

/* Switch state structure */
typedef struct {
    uint32_t last_read_time;      /* Last read timestamp in ms */
    uint8_t debounced_state;      /* Current debounced state (0=open, 1=pressed) */
    uint8_t raw_state;            /* Raw GPIO state */
    uint8_t state_changed;        /* Flag: 1 if state changed since last read */
} switch_state_t;

/* Initialize GPIO for switch on PC7 (Input with Pull-Up) */
void Switch_Init(void);

/* Read raw switch state (no debouncing) */
uint8_t Switch_Read_Raw(void);

/* Read debounced switch state with state change tracking */
uint8_t Switch_Read_Debounced(switch_state_t* state);

/* Simple polling test - returns 1 if switch pressed (with debounce) */
uint8_t Switch_Is_Pressed(void);

/* Reset switch state tracking */
void Switch_Reset_State(switch_state_t* state);

/* Test function for switch input */
void Switch_Test(void);

#endif /* SWITCH_INPUT_H */
