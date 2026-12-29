#pragma once

/*
  FIELDLOG

  Developer: Matthew Valencia

  DESCRIPTION: Embedded sample documentation system for environmental
  sample collection using RFID authentication, IR remote commands
  and environmental light readings

  Each sample contains:
  - Sample ID
  - Researcher ID
  - Collection date and time
  - Average light reading
  - Minimum light reading
  - Maximum light reading
  - Number of sensor readings
*/

// ==================== SETUP ====================

// Initializes hardware and FreeRTOS resources
void setup();

// Unused Arduino loop since FreeRTOS tasks manage system operations
void loop();

// Configures GPIO pins and initial output states
// param: n/a
// return: n/a
void initializeGPIO();

// Initializes I2C and SPI communication
// param: n/a
// return: n/a
void initializeCommunication();

// Initializes LCD, RTC, RFID reader and IR receiver
// param: n/a
// return: n/a
void initializePeripherals();

// Configures LED and buzzer PWM
// param: n/a
// return: n/a
void initializePWM();

// Creates FreeRTOS communication queues
// param: n/a
// return: n/a
void initializeQueues();

// Creates binary semaphores and I2C mutex
// param: n/a
// return: n/a
void initializeSynchronization();

// Creates FreeRTOS tasks and assigns cores and priorities
// param: n/a
// return: n/a
void initializeTasks();

// Configures hardware timers and attaches ISRs
// param: n/a
// return: n/a
void initializeTimers();


// ==================== CONTROLLER TASK ====================

// Manages system state, sensor readings and user commands every 10 ms
// param: pvParameters - unused FreeRTOS task parameter
// return: n/a
void ControllerTask(void *pvParameters);

// Processes qSensor readings for LED brightness and sample collection
// param: n/a
// return: n/a
void processSensorReadings();

// Updates running sum, min, max and reading count
// param: lightValue - photoresistor ADC reading
// return: n/a
void recordMeasurement(int lightValue);

// Processes pending commands from qCommands
// param: n/a
// return: n/a
void processUserCommands();

// Validates command based on current system state
// param: command - user command to validate
// return: true if command is allowed, false otherwise
bool canExecuteCommand(UserCommand command);

// Executes function associated with validated command
// param: command - user command to execute
// return: n/a
void executeCommand(UserCommand command);


// ==================== AUTHENTICATION AND SESSION CONTROL ====================

// Signs in, signs out or switches researchers based on RFID tap
// param: researcherID - ID associated with RFID card
// return: n/a
void handleRFID(int researcherID);

// Toggles between standby and locked states and clears researcher ID
// param: n/a
// return: n/a
void toggleStandby();


// ==================== SAMPLE COLLECTION ====================

/*
  COLLECTION LIFECYCLE:
  1. Validate collection request
  2. Initialize sample with researcher ID and RTC timestamp
  3. Reset measurements
  4. Collect light readings for 10 seconds
  5. Calculate sample statistics
  6. Send sample to LoggerTask
  7. Wait for storage confirmation
*/

// Validates and starts new sample collection
// param: n/a
// return: n/a
void startCollection();

// Checks whether collection duration has elapsed
// param: n/a
// return: n/a
void updateCollection();

// Cancels collection without saving sample
// param: n/a
// return: n/a
void cancelCollection();

// Finalizes sample statistics and requests storage
// param: n/a
// return: n/a
void finishCollection();


// ==================== COLLECTION HELPERS ====================

// Checks system state and available storage
// param: n/a
// return: true if collection can begin, false otherwise
bool canStartCollection();

// Initializes sample ID, researcher ID and RTC timestamp
// param: n/a
// return: true if valid RTC timestamp obtained, false otherwise
bool initializeSample();

// Resets running sum, min, max and reading count
// param: n/a
// return: n/a
void resetMeasurements();

// Calculates and stores final light measurement statistics
// param: n/a
// return: n/a
void calculateSampleStatistics();

// Sends completed sample through qSamples and notifies LoggerTask
// param: n/a
// return: n/a
void requestSampleSave();


// ==================== LOGGER CONTROL AND RESPONSES ====================

// Changes system state to EXPORTING and notifies LoggerTask
// param: n/a
// return: n/a
void startExport();

// Extracts response type and stored sample count from notification
// param: n/a
// return: n/a
void processLoggerResponse();

// Updates sample information and LCD message based on logger response
// param: response - logger operation result
// return: n/a
void handleLoggerResponse(LoggerResponseType response);


// ==================== DISPLAY STATE MANAGEMENT ====================

// ControllerTask determines display content
// DisplayFeedbackTask controls physical output hardware

// Publishes latest DisplayState through qDisplay
// param: n/a
// return: n/a
void updateDisplayState();

// Copies current system information into DisplayState
// param: n/a
// return: n/a
void updateDisplayInformation();

// Adjusts LED brightness based on ambient light
// param: n/a
// return: n/a
void updateLEDBrightness();

// Clears temporary message after 3 seconds
// param: n/a
// return: n/a
void updateTemporaryMessage();

// Selects LCD content based on system state
// param: n/a
// return: n/a
void updateDisplayContent();

// Displays researcher name and sample count or temporary message
// param: n/a
// return: n/a
void displayReadyScreen();

// Updates collection countdown and LCD content
// param: n/a
// return: n/a
void displayCollectingScreen();

// Calculates remaining collection time rounded up to whole seconds
// param: n/a
// return: remaining collection time in seconds
int calculateRemainingSeconds();

// Updates DisplayState text without accessing physical LCD
// param: line1 - first LCD row
// param: line2 - second LCD row
// return: n/a
void setDisplayText(const char *line1, const char *line2);


// ==================== TEMPORARY INFORMATION SCREENS ====================

// Stores temporary LCD message for 3 seconds
// param: line1 - first message row
// param: line2 - second message row
// return: n/a
void showMessage(const char *line1, const char *line2);

// Displays last successfully stored sample ID and average light
// param: n/a
// return: n/a
void showLastSample();

// Displays current RTC date and time
// param: n/a
// return: n/a
void showTime();

// Displays remaining sample storage capacity
// param: n/a
// return: n/a
void showStorage();


// ==================== DISPLAY FEEDBACK TASK ====================

// Updates physical LCD, LEDs and buzzer using qDisplay every 250 ms
// param: pvParameters - unused FreeRTOS task parameter
// return: n/a
void DisplayFeedbackTask(void *pvParameters);


// ==================== LCD CONTROL ====================

// Updates LCD only when text changes using mutexI2C
// param: view - latest display state
// return: n/a
void updateLCDIfChanged(const DisplayState &view);

// Updates LCD text and backlight
// param: line1 - first LCD row
// param: line2 - second LCD row
// return: n/a
void updateLCD(const char *line1, const char *line2);

// Formats text into a 16-character LCD row
// param: line - text to display
// param: row - LCD row index (0 or 1)
// return: n/a
void printLCDLine(const char *line, int row);


// ==================== LED CONTROL ====================

// Controls LED brightness and blinking based on system state
// param: view - latest display state
// return: n/a
void updateLEDs(const DisplayState &view);


// ==================== BUZZER CONTROL ====================

// Handles countdown beeps and disables buzzer outside collection
// param: view - latest display state
// return: n/a
void updateCollectionBuzzer(const DisplayState &view);

// Enables or disables 2000 Hz buzzer tone
// param: enabled - true to enable buzzer, false to disable
// return: n/a
void updateBuzzer(bool enabled);


// ==================== IR REMOTE CONTROL ====================

/*
  IR REMOTE BUTTON MAPPING:

  Button 1: Collect sample
  Button 2: Export samples
  Button 3: Cancel collection
  Button 4: Display last sample
  Button 5: Display date and time
  Button 6: Display remaining storage
  Power button: Toggle standby
*/

// Waits for semIR and sends decoded commands to ControllerTask
// param: pvParameters - unused FreeRTOS task parameter
// return: n/a
void IRReceiverTask(void *pvParameters);

// Reads decoded IR signal and ignores held-button repetitions
// param: command - output reference for decoded command
// return: true if valid command received, false otherwise
bool readIRCommand(CommandType &command);

// Converts IR button code into system command
// param: code - decoded IR button code
// param: command - output reference for decoded command
// return: true if button code recognized, false otherwise
bool decodeIRButton(int code, CommandType &command);

// Sends decoded command through qCommands without blocking
// param: decodedCommand - command associated with IR button
// return: n/a
void sendIRCommand(CommandType decodedCommand);


// ==================== IR HARDWARE TIMER ====================

// 1 MHz timer with 64 Hz interrupt (15.625 ms)
// Gives semIR to unblock IRReceiverTask
// IR waveform decoding handled by IRremote library
// param: n/a
// return: n/a
void IRAM_ATTR irTimerISR();


// ==================== RFID AUTHENTICATION ====================

// Checks for RFID cards every 100 ms and sends RFID_TAP commands
// param: pvParameters - unused FreeRTOS task parameter
// return: n/a
void RFIDReaderTask(void *pvParameters);

// Detects RFID card and identifies associated researcher
// param: n/a
// return: researcher ID or -1 if no recognized card
int readResearcherCard();

// Detects and selects RFID card
// param: n/a
// return: true if card successfully detected and selected, false otherwise
bool detectRFIDCard();

// Converts UID bytes into uppercase hexadecimal string
// param: n/a
// return: RFID card UID string
String readCardUID();

// Searches registered researcher UIDs
// param: uid - RFID card UID string
// return: matching researcher ID or -1 if unrecognized
int findResearcherID(const String &uid);

// Retrieves researcher name using researcher ID
// param: researcherID - registered researcher index
// return: researcher name or "No researcher" if invalid
const char* getResearcherName(int researcherID);

// Prevents repeated commands from held RFID cards
// Clears last researcher after 3 consecutive unsuccessful readings
// param: researcherID - current RFID reading result
// param: lastResearcher - reference to last successfully queued researcher ID
// param: absentCount - reference to consecutive unsuccessful reading count
// return: n/a
void processRFIDReading(int researcherID, int &lastResearcher,
                        int &absentCount);

// Sends RFID_TAP command through qCommands without blocking
// param: researcherID - ID associated with RFID card
// return: true if command successfully queued, false otherwise
bool sendRFIDCommand(int researcherID);


// ==================== SENSOR ACQUISITION ====================

// Collects light readings at 50 Hz using semSensor and qSensor
// Readings used for LED brightness and active sample collection
// param: pvParameters - unused FreeRTOS task parameter
// return: n/a
void SensorReadTask(void *pvParameters);

// Reads photoresistor and records acquisition timestamp
// param: n/a
// return: SensorReading containing ADC value and millis() timestamp
SensorReading readPhotoresistor();


// ==================== SENSOR HARDWARE TIMER ====================

// 1 MHz timer with 50 Hz interrupt (20 ms)
// Gives semSensor to unblock SensorReadTask
// ADC acquisition occurs outside ISR
// param: n/a
// return: n/a
void IRAM_ATTR sensorTimerISR();


// ==================== REAL-TIME CLOCK ====================

// RTC maintains calendar date and time using backup battery
// RTC and LCD share I2C bus protected by mutexI2C

// Reads and validates RTC timestamp using mutexI2C
// param: sample - reference to sample receiving timestamp
// return: true if valid timestamp obtained, false otherwise
bool readRTC(SampleRecord &sample);

// Copies RTC date and time into sample record
// param: sample - reference to sample receiving timestamp
// param: now - RTC DateTime object
// return: n/a
void setSampleTimestamp(SampleRecord &sample, const DateTime &now);


// ==================== LOGGER TASK ====================

// Manages 100-sample storage array in RAM
// Blocked until notified by ControllerTask to save or export
// Samples lost on restart or power loss
// param: pvParameters - unused FreeRTOS task parameter
// return: n/a
void LoggerTask(void *pvParameters);

// Processes save or export request
// param: request - logger notification value
// param: samples - stored sample array
// param: count - reference to stored sample count
// param: response - output reference for operation result
// return: true if request type recognized, false otherwise
bool processLoggerRequest(uint32_t request, SampleRecord *samples,
                          int &count, LoggerResponseType &response);


// ==================== SAMPLE STORAGE ====================

// Stores sample from qSamples and updates stored sample count
// param: samples - stored sample array
// param: count - reference to stored sample count
// return: SAVE_SUCCESS or SAVE_FAILED
LoggerResponseType saveSample(SampleRecord *samples, int &count);


// ==================== CSV EXPORT ====================

/*
  CSV EXPORT FORMAT:

  BEGIN_EXPORT
  Sample,Researcher,Date,Time,Average,Min,Max,Readings
  [Sample records]
  END_EXPORT

  Export markers identify data stream for future desktop application
  Exporting does not delete stored samples
*/

// Delays export for LCD warning and initiates CSV transmission
// param: samples - stored sample array
// param: count - number of stored samples
// return: EXPORT_SUCCESS or EXPORT_FAILED
LoggerResponseType exportStoredSamples(const SampleRecord *samples,
                                       int count);

// Transmits stored samples through Serial in CSV format
// param: samples - stored sample array
// param: count - number of samples to export
// return: true after Serial transmission completes
bool exportSamples(const SampleRecord *samples, int count);

// Formats and transmits individual sample as CSV row
// param: sample - sample record to export
// return: n/a
void printSampleCSV(const SampleRecord &sample);


// ==================== LOGGER NOTIFICATION ====================

/*
  32-bit logger response notification:

  Bits 31-8: Stored sample count
  Bits 7-0:  Logger response type

  Response types:
  SAVE_SUCCESS
  SAVE_FAILED
  EXPORT_SUCCESS
  EXPORT_FAILED
*/

// Encodes response and sample count into ControllerTask notification
// param: response - logger operation result
// param: count - number of stored samples
// return: n/a
void sendLoggerResponse(LoggerResponseType response, int count);
