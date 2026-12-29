/*
  FIELDLOG

  Developer: Matthew Valencia

*/

#include "Config.h"
#include "Declarations.h"

// ==================== SETUP ====================

void setup() {

  // Serial communication for debugging and CSV export
  Serial.begin(115200);

  initializeGPIO();
  initializeCommunication();
  initializePeripherals();
  initializePWM();

  initializeQueues();
  initializeSynchronization();
  initializeTasks();

  // Start timers after tasks and semaphores are initialized
  initializeTimers();
}

void loop() {

}

// ==================== GPIO ====================

void initializeGPIO() {

  // Inputs
  pinMode(PHOTORESISTOR_PIN, INPUT);
  pinMode(IR_RECEIVER_PIN, INPUT);

  // Outputs
  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  // Oscilloscope pin for measuring sensor task execution time
  pinMode(DEBUG_PIN, OUTPUT);

  // Initially disable all outputs
  digitalWrite(RED_LED_PIN, LOW);
  digitalWrite(GREEN_LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(DEBUG_PIN, LOW);
}

// ==================== COMMUNICATION ====================

void initializeCommunication() {

  // I2C communication for LCD and RTC protected by mutexI2C during task execution
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);

  // SPI communication for RC522 RFID reader
  SPI.begin(RFID_SCK_PIN, RFID_MISO_PIN, RFID_MOSI_PIN, RFID_SS_PIN);
}

// ==================== PERIPHERALS ====================

void initializePeripherals() {

  lcd.init();
  lcd.backlight();
  lcd.clear();

  rtc.begin();

  // Set RTC to compilation time only if RTC lost power
  if (rtc.lostPower()) {
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }

  rfid.PCD_Init();

  // Disable built-in IR LED feedback
  IrReceiver.begin(IR_RECEIVER_PIN, DISABLE_LED_FEEDBACK);
}

// ==================== PWM ====================

void initializePWM() {

  // 1000 Hz LED PWM with 8-bit brightness (0-255)
  ledcAttach(RED_LED_PIN, LED_PWM_FREQ_HZ, LED_PWM_RESOLUTION);
  ledcAttach(GREEN_LED_PIN, LED_PWM_FREQ_HZ, LED_PWM_RESOLUTION);

  // 2000 Hz buzzer PWM with 8-bit resolution
  ledcAttach(BUZZER_PIN, 2000, 8);

  // Initially silence buzzer
  ledcWriteTone(BUZZER_PIN, 0);
}

// ==================== QUEUES ====================

void initializeQueues() {

  // Sensor -> Controller
  // Buffers up to 32 sensor readings
  qSensor = xQueueCreate(SENSOR_QUEUE_LENGTH, sizeof(SensorReading));

  // RFID and IR Receiver -> Controller
  // Buffers up to 16 user commands in arrival order
  qCommands = xQueueCreate(COMMAND_QUEUE_LENGTH, sizeof(UserCommand));

  // Controller -> Logger
  // Buffers up to 4 samples awaiting storage in 100-sample array
  qSamples = xQueueCreate(SAMPLE_QUEUE_LENGTH, sizeof(SampleRecord));

  // Controller -> Display
  // Holds latest display state by overwriting previous state
  qDisplay = xQueueCreate(DISPLAY_QUEUE_LENGTH, sizeof(DisplayState));
}

// ==================== SYNCHRONIZATION ====================

void initializeSynchronization() {

  // Unblocks SensorReadTask at 50 Hz
  semSensor = xSemaphoreCreateBinary();

  // Unblocks IRReceiverTask at 64 Hz
  semIR = xSemaphoreCreateBinary();

  // Prevents simultaneous LCD and RTC access to I2C bus
  mutexI2C = xSemaphoreCreateMutex();
}

// ==================== FREERTOS TASKS ====================

void initializeTasks() {

  // Core 0 - collects sensor readings at 50 Hz using semSensor
  xTaskCreatePinnedToCore(SensorReadTask, "SensorRead", 2048, NULL, 3, &sensorTaskHandle, 0);

  // Core 1 - checks RFID cards every 100 ms and queues researcher commands
  xTaskCreatePinnedToCore(RFIDReaderTask, "RFIDReader", 4096, NULL, 2, &rfidTaskHandle, 1);

  // Core 1 - checks for decoded IR commands at 64 Hz using semIR
  xTaskCreatePinnedToCore(IRReceiverTask, "IRReceiver", 4096, NULL, 2, &irTaskHandle, 1);

  // Core 1 - updates LCD, LEDs and buzzer every 250 ms using qDisplay
  xTaskCreatePinnedToCore(DisplayFeedbackTask, "DisplayFeedback", 4096, NULL, 1, &displayTaskHandle, 1);

  // Core 0 - blocked until notified by controller to store samples
  xTaskCreatePinnedToCore(LoggerTask, "Logger", 4096, NULL, 1, &loggerTaskHandle, 0);

  // Core 1 - processes sensor readings, commands and state transitions every 10 ms
  xTaskCreatePinnedToCore(ControllerTask, "Controller", 4096, NULL, 3, &controllerTaskHandle, 1);
}

// ==================== HARDWARE TIMERS ====================

void initializeTimers() {

  // Independent 1 MHz hardware timers with 1 us resolution
  sensorTimer = timerBegin(1000000);
  irTimer = timerBegin(1000000);

  // 50 Hz (20 ms) - ISR gives semSensor to unblock SensorReadTask
  timerAttachInterrupt(sensorTimer, &sensorTimerISR);
  timerAlarm(sensorTimer, SENSOR_PERIOD_US, true, 0);

  // 64 Hz (15.625 ms) - ISR gives semIR to unblock IRReceiverTask
  timerAttachInterrupt(irTimer, &irTimerISR);
  timerAlarm(irTimer, IR_PERIOD_US, true, 0);

}

