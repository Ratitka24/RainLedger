#include "input.h"
#include "gauge.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct { unsigned pos, fail; enum Fault err; uint8_t id; bool corrupt; } Replay;
static enum Fault read_frame(void *ctx,uint8_t reg,uint8_t *dst,unsigned n)
{
    Replay *r=ctx;
    // First successful burst sequence of l2-bmp180-uart-adc.vcd.
    static const uint8_t trim[]={1,0x98,0xff,0xb8,0xc7,0xd1,0x7f,0xe5,0x7f,0xf5,0x5a,0x71,
                                  0x18,0x2e,0,4,0x80,0,0xdd,0xf9,0x0b,0x34};
    unsigned pos=++r->pos;
    if (r->fail==pos) return r->err;
    if (pos==1) { assert(reg==0xd0 && n==1); *dst=r->id; }
    else if (pos==2) {
        assert(reg==0xaa && n==22);
        memcpy(dst,trim,n);
        if (r->corrupt) dst[0]=dst[1]=0;
    } else {
        assert((pos==4 || pos==6) && reg==0xf6 && n==2);
        dst[0]=pos==4?0x6f:0x82;
        dst[1]=pos==4?0xe2:0x57;
    }
    return OK;
}
static enum Fault command(void *ctx,uint8_t reg,uint8_t value)
{
    Replay *r=ctx;
    ++r->pos;
    assert(reg==0xf4 && ((r->pos==3 && value==0x2e) || (r->pos==5 && value==0x34)));
    return r->fail==r->pos?r->err:OK;
}
static uint32_t end_at(void) { return 30; }
int main(void)
{
    Replay r={.id=0x55};
    Barometer b={.bus={&r,read_frame,command,NULL}};
    assert(!convert(&b,0,false) && !convert(&b,1,true));
    assert(!convert(&b,6,false) && r.pos==3);
    assert(!convert(&b,7,false) && convert(&b,13,false));
    assert(r.pos==6 && !b.error && b.last.pa==99750 && b.last.deci_c==210);
    Weather w;
    assert(compensate(&b.trim,27898,23843,&w)==OK && w.deci_c==150 && w.pa==69964);
    assert(compensate(&b.trim,27898,1,&w)==TRIM);
    assert(compensate(&b.trim,27898,4000,&w)==RANGE);
    Trim bad={0};assert(compensate(&bad,1,1,&w)==TRIM);
    for (unsigned i=1;i<=6;++i) {
        r=(Replay){.id=0x55,.fail=i,.err=i%2?NACK:TIMEOUT};
        b.id=0;
        for (int j=0;j<=12;j+=6) if (convert(&b,j,j==0)) break;
        assert(b.error==r.err && r.pos==i && !b.phase);
    }
    r=(Replay){.id=0x56};assert(identify(&b)==WRONG_ID);
    r=(Replay){.id=0x55,.corrupt=true};assert(identify(&b)==TRIM);
    r=(Replay){.id=0x55}; b.id=0; b.bus.now=end_at;
    assert(!convert(&b,2,true) && b.due==36 && !convert(&b,35,false) && r.pos==3);
    Scale s={0};
    assert(calibrate(&s,0)==100);
    for (int i=0;i<5;++i) calibrate(&s,2050);
    assert(calibrate(&s,4095)==300 && calibrate(&s,4095)==300 && calibrate(&s,4095)==500);
    assert(calibrate(&s,0)==500);
    Contact c={0};
    assert(!tip(&c,true,0) && !tip(&c,true,100));
    assert(!tip(&c,false,110) && !tip(&c,false,130));
    assert(!tip(&c,true,140) && !tip(&c,false,145) && !tip(&c,true,150));
    assert(!tip(&c,true,169) && tip(&c,true,170) && !tip(&c,true,190));
    assert(!tip(&c,false,200) && !tip(&c,false,220) && !tip(&c,true,UINT32_MAX-10));
    assert(tip(&c,true,9));
    puts("PASS BMP180 reference, captured burst, command order, six bus faults, ID, trim, median, lockout, wrap");
}
