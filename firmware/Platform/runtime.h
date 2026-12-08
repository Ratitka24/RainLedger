#pragma once
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
extern SemaphoreHandle_t serial_lock;
extern TaskHandle_t shell_task,sd_task,rain_task,analog_task,air_task;
void os_stats(void);
void diagnostic(void);
void fatal(unsigned code);
