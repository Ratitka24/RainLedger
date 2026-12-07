#include "main.h"
#include "card.h"
#define CS (1u<<12)
#define CLK (1u<<13)
#define DO (1u<<14)
#define DI (1u<<15)
static bool block_address;
static uint8_t spi(unsigned value)
{
    unsigned r=0;
    for (unsigned i=128;i;i>>=1) {
        GPIOB->BSRR=(value&i)?DI:(DI<<16);
        GPIOB->BSRR=CLK;
        r=(r<<1)|((GPIOB->IDR&DO)!=0);
        GPIOB->BSRR=CLK<<16;
    }
    return r;
}
static void end(void) { GPIOB->BSRR=CS; spi(255); }
static unsigned cmd(unsigned c,unsigned a)
{
    end();
    GPIOB->BSRR=CS<<16;
    spi(255);spi(64|c);
    spi(a>>24);spi(a>>16);spi(a>>8);spi(a);
    spi(!c?0x95:c==8?0x87:1);
    for (int i=0;i<12;i++) {
        unsigned r=spi(255);
        if (r<128) return r;
    }
    return 255;
}
bool sd_begin(void)
{
    GPIOB->BSRR=CS|DI|(CLK<<16);
    GPIO_InitTypeDef io={.Pin=CS|CLK|DI,.Mode=GPIO_MODE_OUTPUT_PP,.Speed=GPIO_SPEED_FREQ_HIGH};
    HAL_GPIO_Init(GPIOB,&io);
    io=(GPIO_InitTypeDef){.Pin=DO,.Mode=GPIO_MODE_INPUT,.Pull=GPIO_PULLUP};
    HAL_GPIO_Init(GPIOB,&io);
    for (int i=0;i<12;i++) spi(255);
    if (cmd(0,0)!=1 || cmd(8,0x1aa)!=1) {end();return false;}
    for (int i=0;i<4;i++) spi(255);
    for (int i=0;i<80;i++) {
        cmd(55,0);
        if (!cmd(41,0x40000000)) {
            if (cmd(58,0)) break;
            block_address=(spi(255)&64)!=0;
            spi(255);spi(255);spi(255);
            end();
            return true;
        }
    }
    end();
    return false;
}
bool sd_transfer(unsigned slot,Sector *p,bool write)
{
    unsigned a=slot+64;
    unsigned char *s=(unsigned char*)p;
    bool ok=false;
    if (cmd(write?24:17,block_address?a:a*512)) goto finish;
    if (write) {
        spi(255);spi(254);
        for (int i=0;i<512;i++) spi(s[i]);
        spi(255);spi(255);
        if ((spi(255)&31)!=5) goto finish;
        for (int i=0;i<2048;i++) if (spi(255)==255) {ok=true; break;}
    } else {
        for (int i=0;i<1024;i++) if (spi(255)==254) {
            for (int k=0;k<512;k++) s[k]=spi(255);
            spi(255);spi(255);
            ok=true;
            break;
        }
    }
finish:
    end();
    return ok;
}
