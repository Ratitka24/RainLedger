# RainLedger з FreeRTOS
У firmware/Middlewares/FreeRTOS збережені незмінені tasks, list, queue, heap_4, include, GCC/ARM_CM0 з [V11.1.0](https://github.com/FreeRTOS/FreeRTOS-Kernel/tree/V11.1.0), MIT, SHA-256 архіву тега 0e21928b3bcc4f9bcaf7333fb1c8c0299d97e2ec9e13e3faa2c5a7ac8a3bc573. Без MPU, програмних таймерів та tickless idle. Динамічне виділення обмежене запуском. Heap 8000 Б. SysTick через system_tick викликає HAL і kernel_tick. PendSV та SVC реалізовані портом. Під час завантаження HAL уже отримує мілісекунди. Номінально 1000 Гц, для окремої збірки 100 Гц. Переривання EXTI має пріоритет 0, USART2 — 1, порт M0+ використовує PRIMASK.
 
| Задача | Пріоритет | Слів | Робота |
|---|---|---|---|
| rain | 5 | 220 | контакт і межі сеансу раз за тик. Затримка LED до 60 мс |
| dial | 4 | 196 | ціна з ADC кожні 20 мс, допуск інтервалу 10 мс |
| console | 3 | 244 | RXNE → кільце і сповіщення, ? до 100 мс, S і D |
| air | 2 | 240 | цикл 100 мс, блокування до наступної фази на один тик |
| card | 1 | 236 | два місця для закритих сеансів, запис до 500 мс, читання між записами |
| IDLE | 0 | 120 | залишок часу |
 
```mermaid
flowchart LR
  EXTI -->|час| rain
  dial -->|ціна| rain
  air -->|умови| rain
  rain -->|черга Entry| card
  RXNE -->|FromISR| console
  console -->|сповіщення D| card
  card --> microSD
  rain & dial & air & console & card -->|mutex| USART2
```
 
Монопольна робота з SD після запуску належить card. USART2 серіалізує цілі рядки, тому успадкування пріоритету важливе при блокуванні на передавачі. Дані T та Q описують стан під час формування рядка. Для аналізу меж витіснення використовуються PB6 (card) та PB7 (rain). В окремому записі вони заміняють D1 і D6.
