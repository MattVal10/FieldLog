#pragma once

/*
    FIELDLOG

    Developer: Matthew Valencia

    DESCRIPTION: Defines hardware configuration, system constants,
    data structures and shared variables used throughout FieldLog
*/

// ==================== LIBRARIES ====================

// Peripheral libraries
#include <MFRC522.h>
#include <RTClib.h>
#include <LiquidCrystal_I2C.h>
#include <IRremote.hpp>
#include <Arduino.h>

// FreeRTOS
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>

// Communication protocols
#include <Wire.h>
#include <SPI.h>


// ==================== PIN DEFINITIONS ====================

const int PHOTORESISTOR_PIN = 7;

const int RED_LED_PIN = 5;
const int GREEN_LED_PIN = 6;

const int BUZZER_PIN = 15;

// RFID SPI pins
const int RFID_SS_PIN = 10;
const int RFID_RST_PIN = 14;
const int RFID_SCK_PIN = 12;
const int RFID_MOSI_PIN = 11;
const int RFID_MISO_PIN = 13;

// Shared RTC and LCD I2C pins
const int I2C_SDA_PIN = 8;
const int I2C_SCL_PIN = 9;

const int IR_RECEIVER_PIN = 4;

// Oscilloscope timing measurements
const int DEBUG_PIN = 16;


// ==================== CONSTANTS ====================

// Timer interrupt frequencies
const int SENSOR_FREQ_HZ = 50;
const int IR_FREQ_HZ = 64;

// Timer alarm periods in microseconds
const int SENSOR_PERIOD_US = 1000000 / SENSOR_FREQ_HZ;
const int IR_PERIOD_US = 1000000 / IR_FREQ_HZ;

// Sample collection and storage capacity
const int SAMPLE_DURATION_MS = 10000;
const int MAX_SAMPLES = 100;

// Task periods
const int RFID_PERIOD_MS = 100;
const int IR_PERIOD_MS = 10;
const int DISPLAY_PERIOD_MS = 250;

// LED PWM configuration
const int LED_PWM_FREQ_HZ = 1000;
const int LED_PWM_RESOLUTION = 8;

// Queue capacities
const int SENSOR_QUEUE_LENGTH = 32;
const int COMMAND_QUEUE_LENGTH = 16;
const int SAMPLE_QUEUE_LENGTH = 4;
const int DISPLAY_QUEUE_LENGTH = 1;

const int CONTROLLER_PERIOD_MS = 10;

// Logger notification values
const uint32_t LOGGER_SAVE_REQUEST = 1;
const uint32_t LOGGER_EXPORT_REQUEST = 2;

// LED brightness limits (15%-100%)
const int MIN_LED_BRIGHTNESS = 38;
const int MAX_LED_BRIGHTNESS = 255;

// IR remote button codes
const int IR_BUTTON_1 = 0x45;
const int IR_BUTTON_2 = 0x46;
const int IR_BUTTON_3 = 0x47;
const int IR_BUTTON_4 = 0x44;
const int IR_BUTTON_5 = 0x40;
const int IR_BUTTON_6 = 0x43;
const int IR_BUTTON_POWER = 0x0D;


// ==================== ENUMS AND STRUCTS ====================

enum SystemState {
    LOCKED,
    READY,
    COLLECTING,
    SAVING,
    EXPORTING,
    STANDBY
};

enum CommandType {
    RFID_TAP,
    COLLECT,
    CANCEL_SAMPLE,
    EXPORT,
    SHOW_LAST_SAMPLE,
    SHOW_TIME,
    SHOW_STORAGE,
    TOGGLE_STANDBY
};

// Sensor -> Controller through qSensor
struct SensorReading {
    int lightValue;
    uint32_t timestampMs;
};

// RFID and IR Receiver -> Controller through qCommands
struct UserCommand {
    CommandType type;
    int researcherID;
    uint32_t timestampMs;
};

// Controller -> Logger through qSamples
struct SampleRecord {
    int sampleID;
    int researcherID;

    // RTC timestamp
    int year;
    int month;
    int day;
    int hour;
    int minute;
    int second;

    // Collection statistics
    float averageLight;
    int minLight;
    int maxLight;
    int readingCount;
};

// Controller -> Display through qDisplay
struct DisplayState {
    SystemState state;
    int researcherID;
    int sampleCount;
    int secondsRemaining;
    int ledBrightness;

    // 16 LCD characters + null terminator
    char line1[17];
    char line2[17];
};

enum LoggerResponseType {
    SAVE_SUCCESS,
    SAVE_FAILED,
    EXPORT_SUCCESS,
    EXPORT_FAILED
};

struct LoggerResponse {
    LoggerResponseType type;
    int sampleCount;
};


// ==================== GLOBAL VARIABLES ====================

// Queue handles
QueueHandle_t qSensor = NULL;
QueueHandle_t qCommands = NULL;
QueueHandle_t qSamples = NULL;
QueueHandle_t qDisplay = NULL;

// Binary semaphore handles
SemaphoreHandle_t semSensor = NULL;
SemaphoreHandle_t semIR = NULL;

// Shared I2C mutex
SemaphoreHandle_t mutexI2C = NULL;

// Hardware timer handles
hw_timer_t* sensorTimer = NULL;
hw_timer_t* irTimer = NULL;

// Task handles
TaskHandle_t sensorTaskHandle = NULL;
TaskHandle_t rfidTaskHandle = NULL;
TaskHandle_t irTaskHandle = NULL;
TaskHandle_t controllerTaskHandle = NULL;
TaskHandle_t displayTaskHandle = NULL;
TaskHandle_t loggerTaskHandle = NULL;


// ==================== PERIPHERAL OBJECTS ====================

MFRC522 rfid(RFID_SS_PIN, RFID_RST_PIN);

RTC_DS3231 rtc;

// I2C address 0x27 with 16 columns and 2 rows
LiquidCrystal_I2C lcd(0x27, 16, 2);


// ==================== RESEARCHERS ====================

const int NUM_RESEARCHERS = 2;

// Researcher names and UIDs share matching array indices
const char* researcherNames[] = {
    "Matthew",
    "Researcher 2"
};

const char* researcherUIDs[] = {
    "B9E81703",
    "EC5E0B01"
};


// ==================== CONTROLLER VARIABLES ====================

SystemState systemState = LOCKED;

// -1 indicates no authenticated researcher
int currentResearcher = -1;
int sampleCount = 0;

// Collection timing and running measurements
uint32_t collectionStart = 0;
uint32_t lightSum = 0;

// Initial min and max based on 12-bit ADC range (0-4095)
int minLight = 4095;
int maxLight = 0;
int readingCount = 0;

// Used for automatic LED brightness adjustment
int ambientLight = 0;

// Active and last successfully stored sample
SampleRecord currentSample = {};
SampleRecord lastSample = {};

bool hasLastSample = false;

// Display state
DisplayState display = {};

// Temporary LCD message timing and content
uint32_t messageStart = 0;

bool temporaryMessage = false;

char message1[17] = "";
char message2[17] = "";