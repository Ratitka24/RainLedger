#include "main.h"
#include "instrument.h"
#include <stdarg.h>
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
extern SemaphoreHandle_t serial_lock;
extern TaskHandle_t shell_task;
extern uint32_t _estack,_Min_Stack_Size;
static uint32_t *bottom(void) {return (uint32_t*)((uintptr_t)&_estack-(uintptr_t)&_Min_Stack_Size);}
void paint(void)
{
    for (uint32_t *p=bottom();p+16<(uint32_t*)__get_MSP();p++) *p=0x57ab57ab;
}
uint32_t used(void)
{
    uint32_t *p=bottom();
    while (p<&_estack && *p==0x57ab57ab) p++;
    return (uintptr_t)&_estack-(uintptr_t)p;
}
static volatile uint32_t elapsed;
void clock_tick(void)
{
    uint32_t t=elapsed;
    elapsed=t+(uint16_t)(TIM3->CNT-t);
}
uint32_t micros(void)
{
    uint32_t t,c;
    do { t=elapsed; c=TIM3->CNT; } while(t!=elapsed);
    return t+(uint16_t)(c-t);
}
static Request rx[32];
static volatile unsigned head,tail;
volatile uint32_t lost,ore,received,txfail,edge_time;
void USART2_IRQHandler(void)
{
    unsigned s=USART2->ISR;
    if (s&USART_ISR_ORE) {USART2->ICR=USART_ICR_ORECF;ore++;}
    if (s&USART_ISR_RXNE_RXFNE) {
        uint8_t byte=USART2->RDR;
        received++;
        if (head-tail==32) lost++;
        else {
            rx[head%32]=(Request){micros(),byte};
            __DMB();
            head++;
            if (shell_task) {
                BaseType_t wake=pdFALSE;
                vTaskNotifyGiveFromISR(shell_task,&wake);
                portYIELD_FROM_ISR(wake);
            }
        }
    }
}
int pop(Request *r)
{
    if (head==tail) return 0;
    *r=rx[tail%32];__DMB();tail++;
    return 1;
}
void setup_clock(void)
{
    __HAL_RCC_TIM3_CLK_ENABLE();
    TIM3->PSC=47; TIM3->ARR=65535; TIM3->EGR=1; TIM3->CR1=1;
    GPIO_InitTypeDef io={.Pin=GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5,.Mode=GPIO_MODE_OUTPUT_PP};
    HAL_GPIO_Init(GPIOB,&io);
    HAL_NVIC_SetPriority(USART2_IRQn,1,0);
    HAL_NVIC_EnableIRQ(USART2_IRQn);
    USART2->CR1|=USART_CR1_RXNEIE_RXFNEIE;
}
extern UART_HandleTypeDef huart2;
void report(const char *fmt,...)
{
    va_list args; va_start(args,fmt);
    char line[144]; unsigned n=0;
    while (*fmt && n+13<sizeof line) {
        char c=*fmt++;
        if (c!='%') {line[n++]=c;continue;}
        unsigned v=va_arg(args,unsigned);
        if (*fmt=='d' && (int)v<0) {line[n++]='-';v=0-v;}
        fmt++;
        unsigned i=n;
        do {line[n++]='0'+v%10;v/=10;} while (v);
        for (unsigned j=n-1;i<j;i++,j--) {
            c=line[i];line[i]=line[j];line[j]=c;
        }
    }
    va_end(args);
    line[n++]='\r';line[n++]='\n';
    if (serial_lock) xSemaphoreTake(serial_lock,portMAX_DELAY);
    if (HAL_UART_Transmit(&huart2,(uint8_t*)line,n,50)!=HAL_OK) txfail++;
    if (serial_lock) xSemaphoreGive(serial_lock);
}
