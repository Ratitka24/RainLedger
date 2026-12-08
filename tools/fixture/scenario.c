#include "wokwi-api.h"
static pin_t tip,level,clamp;
static uart_dev_t uart;
static uint32_t scenario;
static uint8_t flood[768];
static void send(uint8_t ch) { static uint8_t buf;buf=ch;uart_write(uart,&buf,1); }
static void step(void *unused)
{
    (void)unused;
    uint32_t ms=(get_sim_nanos()+500000)/1000000;
    unsigned b=ms%5000,cycle=ms/5000;
    bool down=false,fault=false;
    float value=2.5f;
    if (scenario==2) {
        unsigned p=ms%30000;
        down=(p>=3000 && p<4250 && p%400<130);
        value=p<3700?0:p<4550?5:2.5f;
        if (p==8100 || p==23000) send('?');
    }
    if (scenario==3 || scenario==4) {
        unsigned offset=55+(cycle*197+cycle*cycle*73)%575;
        if (b==2000) send('D');
        down=cycle%6!=5 && b>=2000+offset && b<2200+offset;
        if (b>=2010 && b<=4010 && b%200==10) send('?');
        value=cycle%2?5:0;
        if (scenario==4 && ms==2300) uart_write(uart,flood,sizeof flood);
    }
    if (scenario==5) {
        down=ms<1800 || (ms>=2400 && ms<5400 && ms%400<140);
        fault=ms<300 || (ms>=3100 && ms<3890);
        value=ms<3100?0:5;
        if (ms==13500) send('D');
    }
    if (scenario==6 && ms>=2000 && ms<32000) {
        unsigned interval=200>>(ms-2000)/5000;
        if (b==2000) send('D');
        else if (ms%interval==0) send('?');
    }
    if (scenario==7 && ms==2000) send('D');
    if (!down && scenario==8) down=ms>=2400 && ms<2700;
    if (ms==5000 || (ms>=10000 && ms%30000==10000) || ms==204000 || ms==180000 || ms==3605000 || (ms==33000 && scenario==6)) send('S');
    pin_write(tip,!down);
    pin_dac_write(level,value);
    pin_mode(clamp,fault?OUTPUT_LOW:INPUT);
}
void chip_init(void)
{
    scenario=attr_read(attr_init("scenario",1));
    for(unsigned i=0;i<sizeof flood;i++) flood[i]='?';
    tip=pin_init("TIP",OUTPUT_HIGH);
    level=pin_init("LEVEL",ANALOG);
    clamp=pin_init("CLAMP",INPUT);
    uart_config_t conf={.tx=pin_init("TX",OUTPUT_HIGH),.rx=pin_init("RX",INPUT),.baud_rate=115200};
    uart=uart_init(&conf);
    timer_config_t cfg={.callback=step};
    timer_start(timer_init(&cfg),1000,true);
}
