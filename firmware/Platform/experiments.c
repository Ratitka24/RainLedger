#include "runtime.h"
#include "main.h"
#include "instrument.h"
#if DIAG==1
static SemaphoreHandle_t locks[2];
static TaskHandle_t high,medium,low;
static volatile unsigned mode,sent,switch_time,wait_time,inherit,runs;
static void burn(unsigned us)
{
    unsigned t=micros();
    while (micros()-t<us) __NOP();
}
static void fast(void *unused)
{
    (void)unused;
    for (;;) {
        ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
        switch_time=micros()-sent;
        xTaskNotifyGive(medium);
        unsigned t=micros();
        xSemaphoreTake(locks[mode],portMAX_DELAY);
        wait_time=micros()-t;
        xSemaphoreGive(locks[mode]);
    }
}
static void background(void *unused)
{
    (void)unused;
    while (1) {
        ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
        burn(20000);
        runs++;
    }
}
static unsigned runtime(TaskHandle_t h)
{
    TaskStatus_t st; vTaskGetInfo(h,&st,pdFALSE,eInvalid);
    return st.ulRunTimeCounter;
}
static void slow(void *unused)
{
    (void)unused;
    for (unsigned i=0;i<60;i++) {
        mode=i%2;
        xSemaphoreTake(locks[mode],portMAX_DELAY);
        sent=micros();
        xTaskNotifyGive(high);
        inherit=uxTaskPriorityGet(NULL);
        burn(5000);
        xSemaphoreGive(locks[mode]);
        report("INV %u %u %u %u %u",i,mode,switch_time,wait_time,inherit);
        vTaskDelay(pdMS_TO_TICKS(5));
    }
    QueueHandle_t q=xQueueCreate(4,sizeof(unsigned));
    unsigned lost=0;
    for (unsigned i=0;i<32;i++) if (xQueueSend(q,&i,0)!=pdPASS) lost++;
    unsigned t=micros();
    BaseType_t rc=xQueueSend(q,&t,pdMS_TO_TICKS(5));
    report("QUEUE %u %u %u %u",uxQueueMessagesWaiting(q),lost,rc,micros()-t);
    TaskHandle_t idle=xTaskGetIdleTaskHandle();
    vTaskDelay(10);
    unsigned a=runtime(idle),b=runtime(medium),c=runs;
    vTaskPrioritySet(NULL,5);
    taskYIELD();
    unsigned before=runtime(low);
    xTaskNotifyGive(medium);
    unsigned start=micros();
    burn(200000);
    unsigned elapsed=micros()-start,starved=runs-c;
    taskYIELD();
    report("STARVE %u %u %u %u %u",elapsed,starved,runtime(low)-before,runtime(idle)-a,runtime(medium)-b);
    vTaskDelay(1);
    report("RELEASE %u",runs-c);
    for (;;) vTaskDelay(1000);
}
void diagnostic(void)
{
    report("DIAG INV");
    locks[0]=xSemaphoreCreateBinary();xSemaphoreGive(locks[0]);
    locks[1]=xSemaphoreCreateMutex();
    xTaskCreate(fast,"high",212,NULL,4,&high);
    xTaskCreate(background,"middle",196,NULL,3,&medium);
    xTaskCreate(slow,"low",300,NULL,1,&low);
}
#elif DIAG
static void deep(void *unused)
{
    (void)unused;
    volatile uint32_t scratch[112];
    for (int i=0;i<112;i++) scratch[i]=i;
    vTaskDelay(3);
    report("RESUMED %u %u",scratch[111],uxTaskGetStackHighWaterMark(NULL));
    for (;;) vTaskDelay(1000);
}
void diagnostic(void)
{
    report("DIAG %u heap %u",DIAG,configTOTAL_HEAP_SIZE);
    // Reserve space below the reduced stack to isolate the intentional overflow.
    if (DIAG!=4 && !pvPortMalloc(640)) fatal(8005);
    xTaskCreate(deep,"short",DIAG==4?300:112,NULL,2,NULL);
}
#endif
