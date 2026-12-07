# Залежності входів

```mermaid
graph TD
Core[Core: main, IRQ] --> Bench[Platform: bench]
Core --> HAL[STM32C0 HAL]
Bench --> App[App: contact and scale]
Bench --> Gauge[Devices: BMP180]
Bench --> Board[Platform: board]
Board --> HAL
Board --> Wire[Devices: Wire contract]
Gauge --> Wire
Replay[tests: byte replay] --> Wire
```

У Core залишаються генератор і дескриптори. Після регенерації звірити USER CODE і Makefile. Board задає рівні та виводи, bench поєднує входи. App та Devices включають лише власні і стандартні заголовки. tools/layers.py перевіряє транзитивний список cc -MM. Драйвер одержує контекст, read, write і годинник за адресами функцій. На хості їх замінює Replay.

Вендорські джерела в Drivers: STM32C0 HAL 1.0.1, CMSIS Core 5.3, Device 1.0.0. RCC, FLASH і PWR потрібні для запуску, CORTEX для SysTick та NVIC, EXTI і GPIO для фронтів, UART для консолі, ADC для шкали, I2C для початкової конфігурації. DMA визначає типи дескрипторів HAL, передавань DMA немає. CI на pull_request викликає make build і make test. Ціль 90 % рядків і 80 % гілок кожного переносного шару, бо перевірки помилок вміщуються в один рядок. assert перериває весь прогін на першому збої та не формує звіту окремих випадків.
