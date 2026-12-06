#include "main.h"
#include "board.h"
#include "input.h"
#include <stdio.h>

void bench(void)
{
    Scale scale={0};
    Contact c={0};
    Barometer b={.bus=air_wire()};
    uint32_t adc_at=0, air_at=0;
    uint16_t code=0;
    unsigned tips=0,samples=0,adc_errors=0;
    printf("RainLedger L2\r\n");
    enum Fault anomaly=probe_empty();
    printf("TEST addr=76 fault=%u\r\n",anomaly);
    for (;;) {
        uint32_t now=HAL_GetTick();
        bool raw=contact_down();
        if (raw!=c.raw) { c.raw=raw; c.since=now; }
        if (contact_quiet(now) && now-c.since>=21 && tip(&c,raw,now)) {
            flip_led();
            printf("TIP ms=%lu n=%u um=%u\r\n",now,++tips,scale.um);
        }
        if ((int32_t)(now-adc_at)>=0) {
            adc_at=now+20;
            if (sample_adc(&code)) calibrate(&scale,code);
            else ++adc_errors;
        }
        bool launch=(int32_t)(now-air_at)>=0;
        if (launch) air_at=now+100;
        if (convert(&b,now,launch)) {
            if (++samples==1) printf("SELF gpio=%u adc_err=%u id=%02X air_err=%u\r\n",c.raw,adc_errors,b.id,b.error);
            printf("OBS ms=%lu raw=%u um=%u gpio=%u n=%u Pa=%ld dC=%ld fault=%u adc_err=%u\r\n",
                now,code,scale.um,c.raw,tips,b.error?0L:b.last.pa,b.error?0L:b.last.deci_c,b.error,adc_errors);
        }
    }
}
