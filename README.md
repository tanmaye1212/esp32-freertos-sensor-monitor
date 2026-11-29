# ESP32 FreeRTOS Sensor Monitor

A small embedded project that reads an analog sensor, decides whether the value is in an alarm state, and logs the result, using three FreeRTOS tasks that communicate through queues. It runs on a real ESP32 or in the free Wokwi simulator, so no hardware is needed to try it.

## What it demonstrates
- Splitting firmware into separate FreeRTOS tasks with priorities
- Passing data safely between tasks with queues
- Fixed-rate sampling with `vTaskDelayUntil`
- Alarm logic with hysteresis, so the LED does not flicker near the threshold
- ADC reading and GPIO output on a microcontroller

## How it works
```
sensorTask (prio 3) --sensorQueue--> processTask (prio 2) --logQueue--> loggerTask (prio 1)
 reads ADC every 500 ms              sets alarm, drives LED               prints to Serial
```
1. **sensorTask** reads the ADC every 500 ms and converts it to volts (`raw * 3.3 / 4095`).
2. **processTask** waits on the queue (using no CPU while idle). The alarm turns ON at raw >= 3000 and OFF only when the value drops below 2800.
3. **loggerTask** prints one line per reading.

Sample output:
```
[    1500 ms] raw=1024  volts=0.83 V  alarm=off
[    2000 ms] raw=3150  volts=2.54 V  alarm=ON
```

## Hardware (or simulated)
| Part | ESP32 pin |
|---|---|
| Potentiometer wiper (sensor) | GPIO 34 |
| Potentiometer VCC / GND | 3V3 / GND |
| LED anode (add a 220 ohm resistor on real hardware) | GPIO 26 |
| LED cathode | GND |

## Run it in the browser (no hardware)
1. Go to https://wokwi.com and start a new **ESP32** project.
2. Replace `sketch.ino` and `diagram.json` with the files from this repo.
3. Press Start, open the Serial Monitor, and turn the potentiometer. The LED turns on above the alarm level.

## Run it on a real ESP32
Use the Arduino IDE with the ESP32 board package, or PlatformIO. Select your ESP32 board, upload `sketch.ino`, and open the Serial Monitor at 115200 baud.

## Ideas for extending it
- Add a watchdog timer to reset the board if a task hangs
- Replace the potentiometer with a real temperature sensor
- Send readings over Wi-Fi (MQTT or HTTP)
- Add a mutex-protected shared configuration for the threshold

## Author
Tanmaye M S, Electronics and Communication Engineering, Bengaluru
LinkedIn: https://linkedin.com/in/tanmaye-ms

## License
MIT
