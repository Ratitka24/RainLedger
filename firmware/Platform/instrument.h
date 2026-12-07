#pragma once
#include <stdint.h>
void paint(void);
uint32_t used(void);
void setup_clock(void);
uint32_t micros(void);
void clock_tick(void);
void report(const char *fmt,...);
typedef struct {uint32_t recv; uint8_t ch;} Request;
int pop(Request *r);
extern volatile uint32_t lost,ore,received,txfail,edge_time;
