#include "instrument.h"
#include "main.h"
#include "board.h"
extern ADC_HandleTypeDef hadc1;
extern I2C_HandleTypeDef hi2c1;

void begin_board(void)
{
    GPIO_InitTypeDef io = {.Pin=GPIO_PIN_1|GPIO_PIN_4,.Mode=GPIO_MODE_OUTPUT_PP};
    HAL_GPIO_Init(GPIOA,&io);
    HAL_I2C_DeInit(&hi2c1);
    HAL_GPIO_WritePin(GPIOB,GPIO_PIN_8|GPIO_PIN_9,GPIO_PIN_RESET);
    io=(GPIO_InitTypeDef){.Pin=GPIO_PIN_8|GPIO_PIN_9,.Mode=GPIO_MODE_INPUT,.Pull=GPIO_PULLUP};
    HAL_GPIO_Init(GPIOB,&io);
}
bool contact_down(void) {return HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_10)==GPIO_PIN_RESET;}
void flip_led(void) { HAL_GPIO_TogglePin(Led_GPIO_Port,Led_Pin); }

bool sample_adc(uint16_t *raw)
{
    HAL_GPIO_WritePin(GPIOA,GPIO_PIN_1,GPIO_PIN_SET);
    bool ok=HAL_ADC_Start(&hadc1)==HAL_OK && HAL_ADC_PollForConversion(&hadc1,3)==HAL_OK;
    if (ok) *raw=HAL_ADC_GetValue(&hadc1);
    HAL_ADC_Stop(&hadc1);
    HAL_GPIO_WritePin(GPIOA,GPIO_PIN_1,GPIO_PIN_RESET);
    return ok;
}

// Open-drain emulation: output latch is always zero. Release by going high-Z.
#define SCL 8U
#define SDA 9U
static void line(unsigned pin, bool release)
{
    unsigned shift = pin*2;
    MODIFY_REG(GPIOB->MODER,3u<<shift, (release?0u:1u)<<shift);
    for (unsigned i=0;i<16;++i) __NOP();
}
static bool high(unsigned pin) { return (GPIOB->IDR & (1u<<pin))!=0; }

static bool clock_up(void)
{
    line(SCL,true);
    if (high(SCL)) return true;
    uint32_t start=HAL_GetTick();
    while (!high(SCL)) if (HAL_GetTick()-start>=2) return false;
    return true;
}
static enum Fault address(uint8_t a);
static enum Fault send_byte(uint8_t v)
{
    for (unsigned mask=128;mask;mask>>=1) {
        line(SDA,v&mask);
        if (!clock_up()) return TIMEOUT;
        line(SCL,false);
    }
    line(SDA,true);
    if (!clock_up()) return TIMEOUT;
    bool nack=high(SDA);
    line(SCL,false);
    return nack?NACK:OK;
}
static enum Fault address(uint8_t a)
{
    line(SDA,true);
    if (!clock_up() || !high(SDA)) return TIMEOUT;
    line(SDA,false);
    line(SCL,false);
    return send_byte(a);
}
static enum Fault stop_bus(enum Fault e)
{
    line(SCL,false);
    line(SDA,false);
    if (!clock_up()) e=TIMEOUT;
    line(SDA,true);
    HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,GPIO_PIN_RESET);
    return e;
}
static enum Fault get(void *ctx,uint8_t reg,uint8_t *dst,unsigned count)
{
    (void)ctx;
    HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,GPIO_PIN_SET);
    enum Fault e=address(0xee);
    if (!e) e=send_byte(reg);
    if (!e) e=address(0xef);
    while (!e && count) {
        uint8_t value=0;
        line(SDA,true);
        for (unsigned j=0;j<8;++j) {
            if (!clock_up()) return stop_bus(TIMEOUT);
            value=value*2+high(SDA);
            line(SCL,false);
        }
        *dst++=value;
        line(SDA,--count==0);
        if (!clock_up()) e=TIMEOUT;
        line(SCL,false);
    }
    return stop_bus(e);
}
static enum Fault put(void *ctx,uint8_t reg,uint8_t value)
{
    (void)ctx;
    HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,GPIO_PIN_SET);
    enum Fault e=address(0xee);
    if (!e) e=send_byte(reg);
    if (!e) e=send_byte(value);
    return stop_bus(e);
}
Wire air_wire(void) {return (Wire){NULL,get,put,HAL_GetTick};}
enum Fault probe_empty(void)
{
    HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,GPIO_PIN_SET);
    return stop_bus(address(0xec));
}

static volatile uint32_t last_edge;
void HAL_GPIO_EXTI_Rising_Callback(uint16_t pin)
{
    if (pin==GPIO_PIN_10) { last_edge=HAL_GetTick(); edge_time=micros(); }
}
void HAL_GPIO_EXTI_Falling_Callback(uint16_t pin)
{
    if (pin==GPIO_PIN_10) { last_edge=HAL_GetTick(); edge_time=micros(); }
}
bool contact_quiet(uint32_t now)
{
    // Extra tick covers phase uncertainty of the 1 ms clock.
    return (int32_t)(now-last_edge)>=21;
}
