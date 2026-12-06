#pragma once
#include <stdbool.h>
#include <stdint.h>

enum Fault { OK, NACK, TIMEOUT, WRONG_ID, TRIM, RANGE, IO };
typedef struct {
    void *ctx;
    enum Fault (*read)(void *, uint8_t reg, uint8_t *dst, unsigned count);
    enum Fault (*write)(void *, uint8_t reg, uint8_t value);
    uint32_t (*now)(void);
} Wire;
typedef struct {
    int16_t ac1, ac2, ac3, b1, b2, mb, mc, md;
    uint16_t ac4, ac5, ac6;
} Trim;
typedef struct { int32_t pa, deci_c; } Weather;
typedef struct {
    Wire bus;
    Trim trim;
    uint32_t due;
    uint16_t ut;
    uint8_t id, phase;
    enum Fault error;
    Weather last;
} Barometer;
enum Fault compensate(const Trim *t, uint16_t ut, uint16_t up, Weather *out);
enum Fault identify(Barometer *b);
bool convert(Barometer *b, uint32_t ms, bool launch);
