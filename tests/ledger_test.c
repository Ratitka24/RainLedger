#include "journal.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static Sector media[33];
static int cut=512;
static bool transfer(unsigned i,Sector *s,bool w)
{
    if(w) memcpy(&media[i],s,cut);
    else *s=media[i];
    return !w || cut==512;
}
int main(void)
{
    Ledger l={.open.seq=1}; Entry e={0};
    assert(advance(&l,0,100,&e)==(START|TIP));
    advance(&l,1500,100,&e);advance(&l,1999,500,&e);
    assert(l.open.peak==12600 && l.open.um==700);
    advance(&l,2000,500,&e);
    assert(l.amount==500 && l.open.peak==12600);
    assert(!advance(&l,3999,0,&e) && advance(&l,4000,0,&e)==GAP);
    assert(advance(&l,7999,500,&e)==TIP && !l.gap);
    assert(advance(&l,13999,100,&e)==(CLOSE|START|TIP) && e.um==1700 && e.tips==5);
    l=(Ledger){0};advance(&l,UINT32_MAX-1999,100,&e);advance(&l,0,500,&e);
    assert(l.open.peak==9000 && advance(&l,6000,0,&e)==CLOSE && e.um==600);
    Journal j={.io=transfer};
    assert(mount_log(&j) && !j.latest);
    for(unsigned i=1;i<=40;i++) {e.seq=i;assert(append(&j,&e));}
    Sector prev=media[41%33]; e.seq=41;
    for(cut=0;cut<512;cut++) {
        media[41%33]=prev;
        assert(!append(&j,&e));
        assert(mount_log(&j) && j.latest==40);
        Entry a;
        for(unsigned i=9;i<=40;i++) assert(fetch(&j,i,&a) && a.um==600);
    }
    assert(append(&j,&e) && mount_log(&j) && j.latest==41);
    media[41%33].row.um++;
    assert(!fetch(&j,41,&e));
    puts("PASS windows and gap boundaries, mixed calibration, wrap, last 32 through 512 cut offsets, corruption");
}
