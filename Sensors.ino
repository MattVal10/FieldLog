/*
  FIELDLOG

  Developer: Matthew Valencia

  DESCRIPTION: Collects environmental light readings at 50 Hz,
  measures sensor execution time and retrieves RTC timestamps
*/

// ==================== SENSOR READ TASK ====================

void SensorReadTask(void *pvParameters) {
  while (true) {
    
    // Block until sensor timer ISR gives semSensor (20 ms)
    xSemaphoreTake(semSensor, portMAX_DELAY);

    // Start oscilloscope timing measurement
    digitalWrite(DEBUG_PIN, HIGH);

    SensorReading reading = readPhotoresistor();

    // Queue reading without blocking. Reading dropped if queue is full
    xQueueSend(qSensor, &reading, 0);

    // End oscilloscope timing measurement
    digitalWrite(DEBUG_PIN, LOW);
  }
}

// ==================== READ PHOTORESISTOR ====================

SensorReading readPhotoresistor() {

  SensorReading reading = {};

  reading.lightValue = analogRead(PHOTORESISTOR_PIN);

  // Timestamp in milliseconds since startup
  reading.timestampMs = millis();

  return reading;
}

// ==================== READ RTC ====================

bool readRTC(SampleRecord &sample) {

  // Exclusive access to shared RTC and LCD I2C bus
  xSemaphoreTake(mutexI2C, portMAX_DELAY);

  bool valid = !rtc.lostPower();

  DateTime now = rtc.now();

  xSemaphoreGive(mutexI2C);

  // Reject timestamp if RTC lost power or date and time are invalid
  if (!valid || !now.isValid()) {
    return false;
  }

  setSampleTimestamp(sample, now);

  return true;
}

// ==================== SET SAMPLE TIMESTAMP ====================

void setSampleTimestamp(SampleRecord &sample, const DateTime &now) {
  sample.year = now.year();
  sample.month = now.month();
  sample.day = now.day();

  sample.hour = now.hour();
  sample.minute = now.minute();
  sample.second = now.second();
}

// ==================== SENSOR TIMER INTERRUPT ====================

void IRAM_ATTR sensorTimerISR() {

  BaseType_t taskWoken = pdFALSE;

  // Unblock SensorReadTask at 50 Hz
  xSemaphoreGiveFromISR(semSensor, &taskWoken);

  // Request context switch if higher priority task was unblocked
  if (taskWoken) {
    portYIELD_FROM_ISR();
  }
}

