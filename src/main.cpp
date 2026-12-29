#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>
#include "esp_task_wdt.h"
#include "sensor_math.h"

static constexpr uint8_t kAdcPin = 34;
static constexpr float kMinVoltage = 0.20f;
static constexpr float kMaxVoltage = 3.10f;
static constexpr TickType_t kSamplePeriod = pdMS_TO_TICKS(100);

struct TelemetrySample {
  uint32_t timestamp_ms;
  float voltage;
  FaultState fault;
};

static QueueHandle_t g_telemetry_queue = nullptr;
static volatile uint32_t g_dropped_samples = 0;

void vTaskSensor(void *pvParameters) {
  (void)pvParameters;
  esp_task_wdt_add(nullptr);
  TickType_t last_wake = xTaskGetTickCount();

  for (;;) {
    uint16_t raw = static_cast<uint16_t>(analogRead(kAdcPin));
    float voltage = adc_raw_to_voltage(raw);
    FaultState fault = evaluate_threshold(voltage, kMinVoltage, kMaxVoltage, true);

    TelemetrySample sample{
      .timestamp_ms = millis(),
      .voltage = voltage,
      .fault = fault
    };

    if (xQueueSend(g_telemetry_queue, &sample, 0) != pdTRUE) {
      g_dropped_samples = g_dropped_samples + 1;
    }

    esp_task_wdt_reset();
    vTaskDelayUntil(&last_wake, kSamplePeriod);
  }
}

void vTaskComm(void *pvParameters) {
  (void)pvParameters;
  esp_task_wdt_add(nullptr);
  TelemetrySample sample{};

  for (;;) {
    if (xQueueReceive(g_telemetry_queue, &sample, pdMS_TO_TICKS(500)) == pdTRUE) {
      Serial.printf(
        "{\"t\":%lu,\"v\":%.3f,\"fault\":%u,\"drops\":%lu}\n",
        static_cast<unsigned long>(sample.timestamp_ms),
        sample.voltage,
        static_cast<unsigned>(sample.fault),
        static_cast<unsigned long>(g_dropped_samples)
      );
    }
    esp_task_wdt_reset();
  }
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);

  g_telemetry_queue = xQueueCreate(16, sizeof(TelemetrySample));
  if (g_telemetry_queue == nullptr) {
    Serial.println("{\"err\":\"queue_init_failed\"}");
    return;
  }

  xTaskCreatePinnedToCore(vTaskSensor, "sensor", 4096, nullptr, 3, nullptr, 1);
  xTaskCreatePinnedToCore(vTaskComm,   "comm",   4096, nullptr, 2, nullptr, 0);
}

void loop() {
  vTaskDelay(pdMS_TO_TICKS(1000));
}