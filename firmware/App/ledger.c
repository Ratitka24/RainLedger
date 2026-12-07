#include "ledger.h"

// A zero price advances time without a bucket movement.
unsigned advance(Ledger *l,uint32_t now,uint16_t price,Entry *closed)
{
    Entry *r=&l->open;
    unsigned flags=0;
    if (r->tips && now-r->last>=6000) {
        *closed=*r;
        *r=(Entry){.seq=r->seq+1};
        l->gap=false;
        flags=CLOSE;
    }
    if (!price) {
        if (r->tips && !l->gap && now-r->last>=2000) {
            flags|=GAP;
            l->gap=true;
        }
        return flags;
    }
    if (!r->tips) {
        flags|=START;
        r->start=l->window=now;
        l->amount=0;
    }
    while (now-l->window>=2000) {
        l->window+=2000;
        l->amount=0;
    }
    r->tips++;
    r->last=now;
    r->um+=price;
    l->amount+=price;
    if (l->amount*18>r->peak) r->peak=l->amount*18;
    l->gap=false;
    return flags|TIP;
}
