/*
    FIELDLOG

    Developer: Matthew Valencia

    DESCRIPTION: Manages sample storage in RAM, CSV export through
    Serial and logger responses to ControllerTask
*/

// ==================== LOGGER TASK ====================

void LoggerTask(void *pvParameters) {

    // Stores up to 100 samples in RAM. Samples lost on power loss or restart
    static SampleRecord samples[MAX_SAMPLES];

    int storedSampleCount = 0;
    uint32_t request;

    while (true) {

        // Block until ControllerTask sends save or export request
        xTaskNotifyWait(0, UINT32_MAX, &request, portMAX_DELAY);

        LoggerResponseType response;

        if (processLoggerRequest(request, samples, storedSampleCount, response)) {
            sendLoggerResponse(response, storedSampleCount);
        }
    }
}

// ==================== PROCESS LOGGER REQUEST ====================

bool processLoggerRequest(uint32_t request, SampleRecord *samples,
                          int &count, LoggerResponseType &response) {

    switch (request) {

        case LOGGER_SAVE_REQUEST:
            response = saveSample(samples, count);
            break;

        case LOGGER_EXPORT_REQUEST:
            response = exportStoredSamples(samples, count);
            break;

        default:
            return false;
    }

    return true;
}

// ==================== SAVE SAMPLE ====================

LoggerResponseType saveSample(SampleRecord *samples, int &count) {

    SampleRecord incomingSample;

    // Retrieve sample without blocking and verify available storage
    if (xQueueReceive(qSamples, &incomingSample, 0) == pdPASS &&
        count < MAX_SAMPLES) {

        samples[count] = incomingSample;
        count++;

        return SAVE_SUCCESS;
    }

    return SAVE_FAILED;
}

// ==================== EXPORT STORED SAMPLES ====================

LoggerResponseType exportStoredSamples(const SampleRecord *samples,
                                       int count) {

    // Allow 500 ms for LCD export warning
    vTaskDelay(pdMS_TO_TICKS(500));

    if (exportSamples(samples, count)) {
        return EXPORT_SUCCESS;
    }

    return EXPORT_FAILED;
}

// ==================== CSV EXPORT ====================

bool exportSamples(const SampleRecord *samples, int count) {

    // Export markers identify CSV data stream
    Serial.println("BEGIN_EXPORT");

    Serial.println("Sample,Researcher,Date,Time,Average,Min,Max,Readings");

    for (int i = 0; i < count; i++) {
        printSampleCSV(samples[i]);

        // Allow other tasks to execute between CSV rows
        vTaskDelay(1);
    }

    Serial.println("END_EXPORT");

    // Wait for Serial transmission to complete
    Serial.flush();

    return true;
}

// ==================== PRINT SAMPLE ====================

void printSampleCSV(const SampleRecord &sample) {

    Serial.printf(
        "%d,%s,%04d-%02d-%02d,%02d:%02d:%02d,%.2f,%d,%d,%d\n",

        sample.sampleID,
        getResearcherName(sample.researcherID),

        sample.year,
        sample.month,
        sample.day,

        sample.hour,
        sample.minute,
        sample.second,

        sample.averageLight,
        sample.minLight,
        sample.maxLight,
        sample.readingCount
    );
}

// ==================== SEND LOGGER RESPONSE ====================

void sendLoggerResponse(LoggerResponseType response, int count) {

    // Encode sample count in bits 31-8 and response type in bits 7-0
    uint32_t responseValue = ((uint32_t)count << 8) | (uint32_t)response;

    xTaskNotify(controllerTaskHandle, responseValue, eSetValueWithOverwrite);
}

