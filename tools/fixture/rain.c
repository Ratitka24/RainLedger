#include "wokwi-api.h"
static pin_t tip,level,clamp;
static void step(void *unused) {
    (void)unused;
    unsigned ms=(unsigned)(get_sim_nanos()/1000000);
    unsigned phase=ms%400;
    bool pulse=ms>=400 && (phase<2 || (phase>=6 && phase<9) || (phase>=12 && phase<140));
    pin_write(tip,!pulse);
    pin_dac_write(level,(float)((ms/1200)%3)*2.5f);
    pin_mode(clamp,(ms>=3200 && ms<3950)?OUTPUT_LOW:INPUT);
}
void chip_init(void) {
    tip=pin_init("TIP",OUTPUT_HIGH);
    level=pin_init("LEVEL",ANALOG);
    clamp=pin_init("CLAMP",INPUT);
    timer_config_t cfg={.callback=step};
    timer_start(timer_init(&cfg),1000,true);
}
