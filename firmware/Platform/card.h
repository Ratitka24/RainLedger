#pragma once
#include "journal.h"
bool sd_begin(void);
bool sd_transfer(unsigned slot,Sector *p,bool write);
