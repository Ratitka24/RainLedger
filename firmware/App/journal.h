#pragma once
#include "ledger.h"
typedef struct {
    uint32_t magic;
    Entry row;
    uint8_t padding[472];
    uint32_t crc;
} Sector;
_Static_assert(sizeof(Sector)==512,"sector length");
typedef bool (*Transfer)(unsigned slot,Sector *buf,bool write);
typedef struct { Transfer io; Sector buf; uint32_t latest,good,corrupt; } Journal;
bool mount_log(Journal *j);
bool fetch(Journal *j,unsigned seq,Entry *e);
bool append(Journal *j,const Entry *e);
