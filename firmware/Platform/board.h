#pragma once
#include "gauge.h"
Wire air_wire(void);
enum Fault probe_empty(void);
bool contact_down(void);
void flip_led(void);
bool sample_adc(uint16_t *raw);
void begin_board(void);
void bench(void);
