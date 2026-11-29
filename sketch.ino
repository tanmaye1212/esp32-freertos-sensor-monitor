/*
 * ESP32 FreeRTOS Sensor Monitor
 * Author: Tanmaye M S
 *
 * Three FreeRTOS tasks that pass data through queues:
 *   sensorTask  -> reads the analog sensor every 500 ms
 *   processTask -> decides whether the value is in alarm and drives the LED
 *   loggerTask  -> prints a formatted log line over Serial
 *
 * Data flow:  sensorTask --(sensorQueue)--> processTask --(logQueue)--> loggerTask
 */
#include <Arduino.h>

// ---- Pins ----
const int SENSOR_PIN = 34;   // ADC input (potentiometer wiper)
const int LED_PIN    = 26;   // Alert LED

// ---- Settings ----
const int ALARM_ON_RAW  = 3000;  // raw ADC value (0-4095) that turns the alarm ON
const int ALARM_OFF_RAW = 2800;  // value must fall below this to turn it OFF (hysteresis)
const uint32_t SAMPLE_PERIOD_MS = 500;

// ---- Data types passed between tasks ----
struct Reading {
  uint32_t timeMs;
  int      raw;
  float    volts;
};

struct LogItem {
  Reading r;
  bool    alarm;
};

QueueHandle_t sensorQueue;
QueueHandle_t logQueue;

// Task 1: sample the sensor at a fixed rate
void sensorTask(void *param) {
  TickType_t lastWake = xTaskGetTickCount();
  for (;;) {
    Reading r;
    r.timeMs = millis();
    r.raw    = analogRead(SENSOR_PIN);
    r.volts  = r.raw * 3.3f / 4095.0f;

    // Do not block if the queue is full; skip this sample instead.
    xQueueSend(sensorQueue, &r, 0);

    // vTaskDelayUntil keeps the period steady even if the loop takes time.
    vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(SAMPLE_PERIOD_MS));
  }
}

// Task 2: apply alarm logic with hysteresis and drive the LED
void processTask(void *param) {
  bool alarm = false;
  Reading r;
  for (;;) {
    // Sleep until a reading arrives (no CPU used while waiting).
    if (xQueueReceive(sensorQueue, &r, portMAX_DELAY) == pdTRUE) {
      if (!alarm && r.raw >= ALARM_ON_RAW)  alarm = true;
      if (alarm  && r.raw <  ALARM_OFF_RAW) alarm = false;

      digitalWrite(LED_PIN, alarm ? HIGH : LOW);

      LogItem item = { r, alarm };
      xQueueSend(logQueue, &item, 0);
    }
  }
}

// Task 3: print log lines
void loggerTask(void *param) {
  LogItem item;
  for (;;) {
    if (xQueueReceive(logQueue, &item, portMAX_DELAY) == pdTRUE) {
      Serial.printf("[%8lu ms] raw=%4d  volts=%.2f V  alarm=%s\n",
                    (unsigned long)item.r.timeMs, item.r.raw, item.r.volts,
                    item.alarm ? "ON" : "off");
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  analogReadResolution(12);

  sensorQueue = xQueueCreate(8, sizeof(Reading));
  logQueue    = xQueueCreate(8, sizeof(LogItem));
  if (sensorQueue == NULL || logQueue == NULL) {
    Serial.println("Queue creation failed");
    while (true) { delay(1000); }
  }

  // name, stack size (bytes), parameter, priority, handle
  xTaskCreate(sensorTask,  "sensor",  2048, NULL, 3, NULL);
  xTaskCreate(processTask, "process", 2048, NULL, 2, NULL);
  xTaskCreate(loggerTask,  "logger",  3072, NULL, 1, NULL);

  Serial.println("ESP32 FreeRTOS Sensor Monitor started");
}

void loop() {
  // All work happens in the tasks above.
  vTaskDelay(pdMS_TO_TICKS(1000));
}
