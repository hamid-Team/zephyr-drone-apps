#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

#include <stdint.h>

extern uint8_t current_state;
extern uint64_t state_timer;

enum {
    STATE_IDLE,
    STATE_ARMED,
    STATE_TAKEOFF,
    STATE_FLYING,
    STATE_DISARMED
};

void state_machine_init(void);
void state_machine_update(uint64_t now);

#endif
