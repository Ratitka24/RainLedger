#include "main.h"
#include "board.h"
extern ADC_HandleTypeDef hadc1;
extern I2C_HandleTypeDef hi2c1;

void begin_board(void)
{
    GPIO_InitTypeDef io = {.Pin=GPIO_PIN_1|GPIO_PIN_4,.Mode=GPIO_MODE_OUTPUT_PP};
    HAL_GPIO_Init(GPIOA,&io);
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

static enum Fault result(HAL_StatusTypeDef rc)
{
    HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,GPIO_PIN_RESET);
    if (rc==HAL_OK) return OK;
    if (rc==HAL_TIMEOUT || (hi2c1.ErrorCode & HAL_I2C_ERROR_TIMEOUT)) return TIMEOUT;
    return (hi2c1.ErrorCode & HAL_I2C_ERROR_AF) ? NACK : IO;
}

static enum Fault get(void *ctx,uint8_t reg,uint8_t *dst,unsigned count)
{
    HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,GPIO_PIN_SET);
    return result(HAL_I2C_Mem_Read(ctx,0xee,reg,I2C_MEMADD_SIZE_8BIT,dst,count,6));
}
static enum Fault put(void *ctx,uint8_t reg,uint8_t value)
{
    HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,GPIO_PIN_SET);
    return result(HAL_I2C_Mem_Write(ctx,0xee,reg,I2C_MEMADD_SIZE_8BIT,&value,1,6));
}
Wire air_wire(void) {return (Wire){&hi2c1,get,put};}
enum Fault probe_empty(void)
{
    HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,GPIO_PIN_SET);
    return result(HAL_I2C_Mem_Write(&hi2c1,0xec,0xf4,I2C_MEMADD_SIZE_8BIT,(uint8_t[]){0x2e},1,6));
}
