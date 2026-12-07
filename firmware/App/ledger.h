#pragma once
#include <stdbool.h>
#include <stdint.h>
typedef struct { uint32_t seq, start, last, tips, um, peak; int32_t pa, dc; } Entry;
typedef struct { Entry open; uint32_t window, amount; bool gap; } Ledger;
enum { GAP=1, CLOSE=2, START=4, TIP=8 };
unsigned advance(Ledger *l,uint32_t now,uint16_t price,Entry *closed);
