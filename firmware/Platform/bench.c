#include "main.h"
#include "board.h"
#include "input.h"
#include "instrument.h"
#include "card.h"
#include "runtime.h"
#if !DIAG
static QueueHandle_t closed_q;

typedef struct { uint32_t n,lo,total,hi; } Sample;
typedef struct { Sample cost; uint32_t due,prev,jitter,skip; } Job;
enum { RAIN, ADCJOB, AIR, PHASE, COMMAND, STORE, READ, CYCLE, LAT, REPLY, EXPORT, COUNT };
static Job jobs[COUNT];
static Scale scale;
static Contact contact;
static Ledger ledger;
static Barometer air;
static Journal journal={.io=sd_transfer};
static uint32_t faults,adc_fail,events,adc_first,air_first,adc_code;
static uint32_t dumped,read_errors,write_errors,closed_at,export_at,remaining,next_seq;
static Entry pending;
static bool ready;
static void record(unsigned id,uint32_t cost)
{
    Sample *s=&jobs[id].cost;
    if (!s->n || cost<s->lo) s->lo=cost;
    if (cost>s->hi) s->hi=cost;
    s->n++; s->total+=cost;
}
static bool release(unsigned id,uint32_t p,uint32_t now)
{
    Job *j=jobs+id;
    if ((int32_t)(now-j->due)<0) return false;
    unsigned late=(now-j->due)/p;
    j->skip+=late;
    j->due+=(late+1)*p;
    uint32_t t=micros();
    if (j->prev) {
        int delta=(int)(t-j->prev)-1000*(int)p;
        unsigned a=delta<0?-delta:delta;
        if (a>j->jitter) j->jitter=a;
    }
    j->prev=t;
    return true;
}
static void rain(void)
{
    uint32_t now=HAL_GetTick();
    bool raw=contact_down();
    if (raw!=contact.raw) {contact.raw=raw;contact.since=now;}
    bool pressed=contact_quiet(now) && now-contact.since>=21 && tip(&contact,raw,now);
    unsigned delay=0;
    if (pressed) {
        flip_led();
        delay=micros()-edge_time;
        record(LAT,delay);
        events++;
    }
    Entry closed;
    unsigned f=advance(&ledger,now,pressed?scale.um:0,&closed);
    if (f&CLOSE) {
        closed.pa=air.error?0:air.last.pa;
        closed.dc=air.error?0:air.last.deci_c;
        if (xQueueSend(closed_q,&closed,0)!=pdPASS) write_errors++;
        xTaskNotifyGive(sd_task);
        report("C %u %u %u %u %u %u",now,closed.seq,closed.tips,closed.um,closed.peak,now-closed.last-6000);
    }
    if (f&GAP) report("G %u %u",now,now-ledger.open.last-2000);
    if (pressed) report("T %u %u %u %u %u %u %u",now,ledger.open.seq,ledger.open.tips,scale.um,ledger.open.um,ledger.open.peak,delay);
}
static void dial(void)
{
    uint16_t raw;
    if (!sample_adc(&raw)) {adc_fail++;return;}
    if (!adc_first) adc_first=HAL_GetTick();
    adc_code=raw;
    uint16_t prev=scale.um;
    if (calibrate(&scale,raw)!=prev) report("A %u %u %u",HAL_GetTick(),raw,scale.um);
}
static void weather(bool start)
{
    unsigned prev=air.error;
    if (!convert(&air,HAL_GetTick(),start)) return;
    if (air.error) faults++;
    if (!air_first || air.error!=prev)
        report("B %u %u %d %d",HAL_GetTick(),air.error,air.error?0:air.last.pa,air.error?0:air.last.deci_c);
    if (!air.error && !air_first) air_first=HAL_GetTick();
}
static void save(void)
{
    closed_at=pending.last+6000;
    GPIOB->BSRR=GPIO_PIN_4;
    bool ok=ready && append(&journal,&pending);
    GPIOB->BRR=GPIO_PIN_4;
    if (!ok) write_errors++;
    report("W %u %u %u %u",HAL_GetTick(),pending.seq,ok,HAL_GetTick()-closed_at);
    pending.seq=0;
}
static void dump_row(void)
{
    Entry row;
    if (fetch(&journal,next_seq,&row))
        report("R %u %u %u %u %d %d",row.seq,row.tips,row.um,row.peak,row.pa,row.dc);
    else read_errors++;
    next_seq++;
    if (!--remaining) {
        GPIOB->BRR=GPIO_PIN_3;
        unsigned us=micros()-export_at;
        record(EXPORT,us);
        report("E %u %u %u",++dumped,us,read_errors);
    }
}
static unsigned stats;
static void command(Request q)
{
    if (q.ch=='?') {
        unsigned us=micros()-q.recv;
        record(REPLY,us);
        GPIOB->BSRR=GPIO_PIN_5;
        report("Q %u %u %u %u %u %d %u",HAL_GetTick(),us,events,ledger.open.um,scale.um,air.error?0:air.last.pa,ready);
        GPIOB->BRR=GPIO_PIN_5;
    }
    if (q.ch=='S') stats=COUNT+1;
    if (q.ch=='D' && !remaining) {
        remaining=journal.latest<32?journal.latest:32;
        next_seq=journal.latest+1-remaining;
        if (remaining) {export_at=micros(); GPIOB->BSRR=GPIO_PIN_3;}
        report("D %u %u",HAL_GetTick(),remaining);
        xTaskNotifyGive(sd_task);
    }
}
static void summary(void)
{
    if (--stats==COUNT) {
        report("X %u %u %u %u %u %u %u %u %u %u",HAL_GetTick(),used(),received,lost,ore,txfail,faults,adc_fail,read_errors,write_errors);
        return;
    }
    Job *j=jobs+stats;
    report("M %u %u %u %u %u %u %u",stats,j->cost.n,j->cost.lo,j->cost.total,j->cost.hi,j->jitter,j->skip);
}
static void init(void)
{
    setup_clock();
    air.bus=air_wire();
    report("RainLedger " REV " RTOS %u",TICK_RATE);
    contact.raw=contact_down();
    report("I %u %u",HAL_GetTick(),contact.raw);
    dial();
    weather(true);
    while (air.phase) weather(false);
    // Retry a slow sensor while the remaining boot budget allows it.
    for (unsigned retry=100; air.error && retry<=400; retry+=100) {
        while (HAL_GetTick()<retry) {}
        weather(true);
        while (air.phase) weather(false);
    }
    ready=sd_begin() && mount_log(&journal);
    ledger.open.seq=journal.latest+1;
    report("BOOT %u %u %u %u %u %u %u %u",HAL_GetTick(),adc_first,air_first,contact_down(),ready,journal.latest,journal.good,journal.corrupt);
    for (int i=0;i<COUNT;i++) jobs[i].due=HAL_GetTick();
}
static void contact_worker(void *arg)
{
    (void)arg;
    while (1) {
        if (release(RAIN,1,HAL_GetTick())) {
            unsigned t=micros();rain();record(RAIN,micros()-t);
        }
        vTaskDelay(1);
    }
}
static void adc_worker(void *arg)
{
    (void)arg;
    TickType_t next=xTaskGetTickCount();
    while (1) {
        if (release(ADCJOB,20,HAL_GetTick())) {
            unsigned t=micros();dial();record(ADCJOB,micros()-t);
        }
        xTaskDelayUntil(&next,pdMS_TO_TICKS(20));
    }
}
static void air_worker(void *arg)
{
    (void)arg;
    TickType_t next=xTaskGetTickCount();
    while (1) {
        if (release(AIR,100,HAL_GetTick())) {
            unsigned t=micros();weather(true);record(AIR,micros()-t);
            while (air.phase) {
                do {vTaskDelay(1);} while ((int32_t)(HAL_GetTick()-air.due)<0);
                t=micros();weather(false);record(PHASE,micros()-t);
            }
        }
        xTaskDelayUntil(&next,pdMS_TO_TICKS(100));
    }
}
static void store_worker(void *arg)
{
    (void)arg;
    for (;;) {
        unsigned t=micros();
        if (xQueueReceive(closed_q,&pending,0)==pdPASS) {save();record(STORE,micros()-t);}
        else if (remaining) {dump_row();record(READ,micros()-t);}
        else ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
    }
}
static void shell_worker(void *arg)
{
    (void)arg;
    unsigned heartbeat=HAL_GetTick(),seq=0;
    while (1) {
        Request q;
        if (pop(&q)) {
            unsigned t=micros();command(q);record(COMMAND,micros()-t);
        } else if (stats) {
            summary();if (!stats) os_stats();
        } else ulTaskNotifyTake(pdTRUE,pdMS_TO_TICKS(20));
        if (HAL_GetTick()-heartbeat>=5000) {
            heartbeat+=5000;
            report("H %u %u %u %u %u %u %u %u %u %u",++seq,HAL_GetTick(),micros(),events,journal.latest,used(),lost,ore,txfail,adc_code);
        }
    }
}
#endif
void bench(void)
{
#if DIAG
    setup_clock();
    diagnostic();
#else
    init();
    GPIO_InitTypeDef probe={.Pin=GPIO_PIN_6|GPIO_PIN_7,.Mode=GPIO_MODE_OUTPUT_PP};
    HAL_GPIO_Init(GPIOB,&probe);
    serial_lock=xSemaphoreCreateMutex();
    closed_q=xQueueCreate(2,sizeof(Entry));
    xTaskCreate(contact_worker,"rain",220,NULL,5,&rain_task);
    xTaskCreate(adc_worker,"dial",196,NULL,4,&analog_task);
    xTaskCreate(shell_worker,"console",244,NULL,3,&shell_task);
    xTaskCreate(air_worker,"air",240,NULL,2,&air_task);
    xTaskCreate(store_worker,"card",236,NULL,1,&sd_task);
#endif
    vTaskStartScheduler();
    fatal(8003);
}
