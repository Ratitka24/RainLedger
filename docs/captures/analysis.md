# Аналіз сигналів ЛР2

Від старту Wokwi 4.1.0, подієвий VCD 1 нс без окремого тригера. D0…7 — SCL, SDA, TX, LED, TIP, ADC, REQ, RX. Для l2-bmp180-uart-adc.vcd запустити звичайний стенд. Для l2-bounce-fault.vcd після make build виконати sh tools/fixture/build.sh і python3 tools/fixture/stand.py /шлях/до/нового/стенда та відкрити його у Wokwi. Додатково потрібен WASI SDK. Декодування з кореня:

```
sigrok-cli -i docs/captures/l2-bmp180-uart-adc.vcd -I vcd:downsample=100 -P i2c:scl=SCL:sda=SDA --protocol-decoder-samplenum
sigrok-cli -i docs/captures/l2-bounce-fault.vcd -I vcd:downsample=200 -P uart:rx=TX:baudrate=115200 -B uart=rx
python3 tools/measure_inputs.py docs/captures/l2*.vcd
```

У .decode один відлік 100 нс. REQ 7,5249 → START 7,5749 мс. Читання з фронтів SCL: SDA падає при високому SCL, 1110111 0 ACK, 11010000 ACK, Sr 1110111 1 ACK, 01010101 NACK, STOP 10,0108 мс. Відступ до AA 75,8 мкс. Періоди 65,75 і 46,25 мкс дають 15,21 і 21,62 кГц на окремих бітах запису та читання замість апаратних 100 кГц. Для 76 високий дев’ятий біт означає відсутність пристрою. Після F4=2E і F4=34 регістр F6 повертає 6FE2 і 8257. Умови збігаються з 21 °C, 99750 Па. Декодовані байти UART у .uart. Перші два біти 17,4 мкс замість 17,36. На додатковому стенді 34 серії брязкоту, 34 реакції за 20,428–24,803 мс, 687 інтервалів ADC 19,021–29,290 мс. SDA низька між 3200 і 3950 мс, 8 відмов, повернення 4038 мс за годинником МК.
