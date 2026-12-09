#include "main.h"
#include "instrument.h"
#include "runtime.h"
uint32_t epoch;
TaskHandle_t shell_task,sd_task,rain_task,analog_task,air_task;
SemaphoreHandle_t serial_lock;
static volatile unsigned running,ticks,tick_total,tick_peak,sw_at,sw_total,sw_count;
extern void kernel_tick(void);
static volatile unsigned deferred,pending_ticks,yield_later,postponed;
void system_tick(void)
{
    if (!running) {HAL_IncTick();clock_tick();return;}
    unsigned start=micros();
    uwTick+=1000/TICK_RATE;
    clock_tick();
    // Keep HAL wall time moving. A tick arriving inside a masked list
    // change must not re-enter the scheduler on the simulated Cortex-M0+.
    pending_ticks++;
    if (__get_PRIMASK()) deferred++;
    else while (pending_ticks) { pending_ticks--; kernel_tick(); }
    unsigned d=micros()-start;
    if (d>tick_peak) tick_peak=d;
    tick_total+=d;
    ticks++;
}
void entering(void *task)
{
    running=1;
    if (sw_count) sw_total+=micros()-sw_at;
    GPIOB->BSRR=(task==sd_task)?GPIO_PIN_6:(GPIO_PIN_6<<16);
    GPIOB->BSRR=(task==rain_task)?GPIO_PIN_7:(GPIO_PIN_7<<16);
}
void leaving(void *task)
{
    (void)task;sw_at=micros();sw_count++;
}
void fatal(unsigned code)
{
    __disable_irq();
    serial_lock=NULL;
    report("FATAL %u",code);
    for (;;) {}
}
void fail(unsigned code) {fatal(code);}
void vApplicationStackOverflowHook(TaskHandle_t task,char *name)
{
    (void)task;(void)name;fatal(8001);
}
void vApplicationMallocFailedHook(void) { fatal(8002); }
void os_stats(void)
{
    report("MASK %u %u %u",deferred,pending_ticks,postponed);
    TaskHandle_t tasks[]={rain_task,analog_task,air_task,shell_task,sd_task,xTaskGetIdleTaskHandle()};
    report("OS %u %u %u %u %u %u %u %u",micros()-epoch,ticks,tick_total,tick_peak,sw_count,sw_total,
           xPortGetFreeHeapSize(),xPortGetMinimumEverFreeHeapSize());
    for (unsigned i=0;i<6;i++) {
        TaskStatus_t s;
        vTaskGetInfo(tasks[i],&s,pdTRUE,eInvalid);
        report("TASK %u %u %u",i,s.ulRunTimeCounter,s.usStackHighWaterMark*4);
    }
}

// The simulator may enter PendSV even while PRIMASK is set. Defer a
// task-level yield requested by FreeRTOS until the outer critical exit.
// ISR yields in the tick handler remain the unmodified port operation.

extern void __real_vPortYield(void);
extern void __real_vPortExitCritical(void);
void __wrap_vPortYield(void)
{
    if (__get_PRIMASK()) {yield_later=1;postponed++;}
    else __real_vPortYield();
}
void __wrap_vPortExitCritical(void)
{
    __real_vPortExitCritical();
    if (yield_later && !__get_PRIMASK()) {
        yield_later=0;
        __real_vPortYield();
    }
}
