// FreeRTOS multitasking demo for ESP32
// 3 LEDs blink at different speeds, and a 4th task reports status.

const int LED1_PIN = 4;
const int LED2_PIN = 18;
const int LED3_PIN = 19;

// Settings for one blinking task
struct BlinkConfig {
  const char *name;
  int pin;
  uint32_t intervalMs;
};

BlinkConfig led1 = {"LED1", LED1_PIN, 500};
BlinkConfig led2 = {"LED2", LED2_PIN, 1000};
BlinkConfig led3 = {"LED3", LED3_PIN, 2000};

// A mutex lets only one task print at a time
SemaphoreHandle_t serialMutex;

// One function, used by three separate tasks
void blinkTask(void *parameter) {
  BlinkConfig *cfg = (BlinkConfig *)parameter;
  pinMode(cfg->pin, OUTPUT);
  bool isOn = false;
  TickType_t lastWake = xTaskGetTickCount();

  for (;;) {  // a task never returns
    isOn = !isOn;
    digitalWrite(cfg->pin, isOn ? HIGH : LOW);

    if (xSemaphoreTake(serialMutex, portMAX_DELAY) == pdTRUE) {
      Serial.printf("[%lu ms] %s %s\n", millis(), cfg->name, isOn ? "ON" : "OFF");
      xSemaphoreGive(serialMutex);
    }

    // Sleep this task only; the others keep running
    vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(cfg->intervalMs));
  }
}

void statusTask(void *parameter) {
  for (;;) {
    if (xSemaphoreTake(serialMutex, portMAX_DELAY) == pdTRUE) {
      Serial.printf("--- Status: running for %lu s ---\n", millis() / 1000);
      xSemaphoreGive(serialMutex);
    }
    vTaskDelay(pdMS_TO_TICKS(3000));
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);

  serialMutex = xSemaphoreCreateMutex();
  if (serialMutex == NULL) {
    Serial.println("Could not create mutex");
    while (true) delay(1000);
  }

  // function, name, stack (bytes), parameter, priority, handle
  xTaskCreate(blinkTask, "LED1", 2048, &led1, 1, NULL);
  xTaskCreate(blinkTask, "LED2", 2048, &led2, 1, NULL);
  xTaskCreate(blinkTask, "LED3", 2048, &led3, 1, NULL);
  xTaskCreate(statusTask, "Status", 2048, NULL, 1, NULL);
}

void loop() {
  vTaskDelay(portMAX_DELAY);  // nothing to do here
}
