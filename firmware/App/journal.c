#include "journal.h"
#include <string.h>
#define MAGIC 0x5241494eu
static uint32_t checksum(const Sector *p)
{
    const unsigned char *s=(const unsigned char*)p;
    unsigned c=~0u;
    for (int i=0;i<508;i++) {
        c^=s[i];
        for (unsigned b=0;b<8;b++) c=(c>>1)^((c&1)?0xedb88320:0);
    }
    return ~c;
}
static bool valid(Sector *p) { return p->magic==MAGIC && p->row.seq && checksum(p)==p->crc; }
bool mount_log(Journal *j)
{
    j->latest=j->good=j->corrupt=0;
    for (unsigned i=0;i<33;i++) {
        if (!j->io(i,&j->buf,false)) return false;
        if (valid(&j->buf) && j->buf.row.seq%33==i) {
            if (j->buf.row.seq>j->latest) j->latest=j->buf.row.seq;
            j->good++;
        } else if (j->buf.magic) j->corrupt++;
    }
    return true;
}
bool fetch(Journal *j,unsigned seq,Entry *e)
{
    if (!j->io(seq%33,&j->buf,false) || !valid(&j->buf) || j->buf.row.seq!=seq) return false;
    *e=j->buf.row;
    return true;
}
bool append(Journal *j,const Entry *e)
{
    j->buf=(Sector){.magic=MAGIC,.row=*e};
    j->buf.crc=checksum(&j->buf);
    Entry check;
    if (!j->io(e->seq%33,&j->buf,true) || !fetch(j,e->seq,&check) ||
        memcmp(e,&check,sizeof check)) return false;
    j->latest=e->seq;
    return true;
}
