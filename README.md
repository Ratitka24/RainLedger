# RainLedger

Миркін Радислав Ігорович, ІО-31

Модель ковшового опадоміра для Nucleo-C031C6. [Вимоги і контрольні приклади](docs/PRD.md) відрізняють ціну одного імпульсу, суму опадів і пік у двосекундному вікні.

1. З кореня виконайте `make clean && make build` з Docker і GNU Make. Результати — `firmware/build/firmware.{elf,hex,bin}`.
2. Відкрийте корінь у VS Code із Wokwi, виконайте **Wokwi: Start Simulator**. Вбудований UART показує запуск. Після **Stop Simulator** зніміть `wokwi.vcd` до наступного запуску.
3. ЛР1 перевіряє запуск HAL, ADC, I²C, USART2 і зміну PA5 щосекунди. ЛР2 додає драйвери, перевірку сигналів і спільне опитування. ЛР3 реалізує журнал у головному циклі. ЛР4 переносить виконання на FreeRTOS для порівняння того самого досліду.

Основа — навчальна заготовка SP-Boilerplate на базі [stm32-hello-wokwi](https://github.com/wokwi/stm32-hello-wokwi). Збережено LICENSE і ліцензії ST/CMSIS у firmware/Drivers. Конфігурація CubeMX зберігається у firmware/firmware.ioc. Після регенерації звірте Makefile та зміни ініціалізації з Git.

Для ЛР2 див. [розведення](docs/pinout.md), [залежності](docs/architecture.md) та [аналіз](docs/captures/analysis.md). Після запуску автоматично виконуються негативна проба, SELF і спільне опитування. Змініть повзунок, утримуйте та відпустіть кнопку. Зовнішній термінал запускається через make monitor (pyserial), make flash підказує шлях до образу симулятора. make test не потребує плати. make coverage використовує clang і LLVM.
