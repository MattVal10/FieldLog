/*
    FIELDLOG

    Developer: Matthew Valencia

    DESCRIPTION: Manages system state, processes sensor readings
    and user commands and coordinates communication between tasks
*/

// ==================== CONTROLLER TASK ====================

void ControllerTask(void *pvParameters) {

    TickType_t lastWakeTime = xTaskGetTickCount();

    while (true) {

        processSensorReadings();
        processUserCommands();
        processLoggerResponse();

        if (systemState == COLLECTING) {
            updateCollection();
        }

        updateDisplayState();

        // Maintain consistent 10 ms task period
        vTaskDelayUntil(&lastWakeTime, pdMS_TO_TICKS(CONTROLLER_PERIOD_MS));
    }
}

// ==================== PROCESS SENSOR READINGS ====================

void processSensorReadings() {

    SensorReading reading;

    // Process all pending sensor readings without blocking
    while (xQueueReceive(qSensor, &reading, 0) == pdPASS) {

        // Update ambient light for automatic LED brightness
        ambientLight = reading.lightValue;

        // Only record measurements within active collection window
        if (systemState == COLLECTING &&
            reading.timestampMs - collectionStart < SAMPLE_DURATION_MS) {

            recordMeasurement(reading.lightValue);
        }
    }
}

// ==================== RECORD MEASUREMENT ====================

void recordMeasurement(int lightValue) {

    lightSum += lightValue;

    minLight = min(minLight, lightValue);
    maxLight = max(maxLight, lightValue);

    readingCount++;
}

// ==================== PROCESS USER COMMANDS ====================

void processUserCommands() {

    UserCommand command;

    // Process pending RFID and IR commands in arrival order
    while (xQueueReceive(qCommands, &command, 0) == pdPASS) {

        if (canExecuteCommand(command)) {
            executeCommand(command);
        }
    }
}

// ==================== COMMAND VALIDATION ====================

bool canExecuteCommand(UserCommand command) {

    // Ignore commands during storage or export operations
    if (systemState == SAVING || systemState == EXPORTING) {
        return false;
    }

    // Allow standby toggle outside SAVING and EXPORTING
    if (command.type == TOGGLE_STANDBY) {
        return true;
    }

    // Ignore all other commands during standby
    if (systemState == STANDBY) {
        return false;
    }

    return true;
}

// ==================== EXECUTE COMMAND ====================

void executeCommand(UserCommand command) {

    switch (command.type) {

        case RFID_TAP:
            handleRFID(command.researcherID);
            break;

        case TOGGLE_STANDBY:
            toggleStandby();
            break;

        case COLLECT:
            startCollection();
            break;

        case CANCEL_SAMPLE:
            cancelCollection();
            break;

        case EXPORT:
            startExport();
            break;

        case SHOW_LAST_SAMPLE:
            showLastSample();
            break;

        case SHOW_TIME:
            showTime();
            break;

        case SHOW_STORAGE:
            showStorage();
            break;

        default:
            break;
    }
}

