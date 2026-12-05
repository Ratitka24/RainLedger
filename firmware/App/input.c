#include "input.h"

uint16_t calibrate(Scale *s, uint16_t code)
{
    s->ring[s->cursor]=code;
    s->cursor=(s->cursor+1)%5;
    if (s->count<5) ++s->count;
    uint16_t sorted[5];
    for (unsigned i=0; i<s->count; ++i) {
        unsigned j=i;
        while (j && sorted[j-1]>s->ring[i]) {
            sorted[j]=sorted[j-1];
            --j;
        }
        sorted[j]=s->ring[i];
    }
    s->um=100+(sorted[s->count/2]*400u+2047)/4095;
    return s->um;
}

bool tip(Contact *c, bool closed, uint32_t ms)
{
    if (closed!=c->raw) { c->raw=closed; c->since=ms; }
    if (ms-c->since<20) return false;
    if (!closed) { c->armed=true; return false; }
    if (!c->armed) return false;
    c->armed=false;
    return true;
}
