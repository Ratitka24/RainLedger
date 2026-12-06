#include "gauge.h"

static uint16_t be(const uint8_t *p) { return (uint16_t)p[0] * 256u + p[1]; }

enum Fault identify(Barometer *b)
{
    uint8_t image[22];
    b->id = 0;
    enum Fault e = b->bus.read(b->bus.ctx, 0xd0, &b->id, 1);
    if (e) return e;
    if (b->id != 0x55) return WRONG_ID;
    e = b->bus.read(b->bus.ctx, 0xaa, image, sizeof image);
    if (e) return e;
    uint16_t k[11];
    for (unsigned i=0; i<11; ++i) {
        k[i] = be(image+2*i);
        if (!k[i] || k[i]==65535) return TRIM;
    }
    b->trim = (Trim){.ac1=k[0],.ac2=k[1],.ac3=k[2],.ac4=k[3],.ac5=k[4],
                     .ac6=k[5],.b1=k[6],.b2=k[7],.mb=k[8],.mc=k[9],.md=k[10]};
    return OK;
}

// Bosch BST-BMP180-DS000-09, section 3.5. Use wide products and OSS=0.
enum Fault compensate(const Trim *t, uint16_t ut, uint16_t up, Weather *out)
{
    int64_t x = ((int64_t)ut-t->ac6)*t->ac5 >> 15;
    if (x+t->md==0) return TRIM;
    int64_t b5 = x + (int64_t)t->mc*2048/(x+t->md);
    int64_t temp = (b5+8)>>4;
    if (temp < -400 || temp > 850) return RANGE;
    int64_t b6 = b5-4000, q = b6*b6 >> 12;
    int64_t b3 = (4*t->ac1 + (t->b2*q>>11) + (t->ac2*b6>>11) + 2)>>2;
    int64_t x3 = ((t->ac3*b6>>13) + (t->b1*q>>16) + 2)>>2;
    int64_t b4 = t->ac4*(x3+32768)>>15;
    if (b4<=0 || up<=b3) return TRIM;
    int64_t b7 = (up-b3)*50000;
    int64_t p = b7<2147483648LL ? b7*2/b4 : b7/b4*2;
    if (p>150000) return RANGE;
    int64_t u = p>>8;
    p += ((u*u*3038>>16) + (-7357*p>>16) + 3791)>>4;
    if (p<30000 || p>110000) return RANGE;
    *out = (Weather){p,temp};
    return OK;
}

// At most one conversion phase per visit. A failed cycle forces a new ID check.
bool convert(Barometer *b, uint32_t ms, bool launch)
{
    uint8_t pair[2];
    enum Fault e = OK;
    if (!b->phase) {
        if (!launch) return false;
        if (!b->id || b->error) e = identify(b);
        if (!e) e = b->bus.write(b->bus.ctx, 0xf4, 0x2e);
        if (!e) { b->phase=1; b->due=(b->bus.now ? b->bus.now() : ms)+6; return false; }
    } else {
        if ((int32_t)(ms-b->due)<0) return false;
        e = b->bus.read(b->bus.ctx,0xf6,pair,2);
        if (!e && b->phase==1) {
            b->ut = be(pair);
            e = b->bus.write(b->bus.ctx,0xf4,0x34);
            if (!e) { b->phase=2; b->due=(b->bus.now ? b->bus.now() : ms)+6; return false; }
        } else if (!e) {
            e = compensate(&b->trim,b->ut,be(pair),&b->last);
        }
    }
    b->phase=0;
    b->error=e;
    return true;
}
