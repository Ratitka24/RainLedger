#pragma once
#include <stdint.h>
#include <stdbool.h>

typedef struct { uint16_t ring[5], um; unsigned count, cursor; } Scale;
typedef struct { uint32_t since; bool raw, armed; } Contact;
uint16_t calibrate(Scale *s, uint16_t code);
bool tip(Contact *c, bool closed, uint32_t ms);
