/*
  FIELDLOG

  Developer: Matthew Valencia

  DESCRIPTION: Manages sample collection, calculates environmental
  light statistics and requests sample storage through LoggerTask
*/

// ==================== START COLLECTION ====================

void startCollection() {

  if (!canStartCollection()) {
    return;
  }

  if (!initializeSample()) {
    return;
  }

  resetMeasurements();

  // Start collection timer and clear temporary LCD message
  collectionStart = millis();
  systemState = COLLECTING;
  temporaryMessage = false;
}

// ==================== UPDATE COLLECTION ====================

void updateCollection() {

  // Finish collection after 10 seconds
  if (millis() - collectionStart >= SAMPLE_DURATION_MS) {
    finishCollection();
  }
}

// ==================== CANCEL COLLECTION ====================

void cancelCollection() {
  if (systemState != COLLECTING) {
    return;
  }

  // Return to READY without saving sample
  systemState = READY;

  showMessage("Sample canceled", "Not saved");
}

// ==================== FINISH COLLECTION ====================

void finishCollection() {

  // Prevent division by zero and storage of empty samples
  if (readingCount == 0) {
    systemState = READY;
    showMessage("Sample failed", "No readings");
    return;
  }

  calculateSampleStatistics();
  requestSampleSave();
}

// ==================== COLLECTION VALIDATION ====================

bool canStartCollection() {

  // Collection requires authenticated researcher in READY state
  if (systemState != READY) {
    return false;
  }

  if (sampleCount >= MAX_SAMPLES) {
    showMessage("Storage full", "100 samples");
    return false;
  }

  return true;
}

// ==================== SAMPLE INITIALIZATION ====================

bool initializeSample() {

  currentSample = {};

  currentSample.sampleID = sampleCount + 1;
  currentSample.researcherID = currentResearcher;

  // Prevent collection without valid RTC timestamp
  if (!readRTC(currentSample)) {
    showMessage("RTC error", "Try again");
    return false;
  }

  return true;
}

// ==================== RESET MEASUREMENTS ====================

void resetMeasurements() {
  lightSum = 0;

  // Initial min and max based on 12-bit ADC range (0-4095)
  minLight = 4095;
  maxLight = 0;
  readingCount = 0;
}

// ==================== SAMPLE STATISTICS ====================

void calculateSampleStatistics() {

  // Cast to float to preserve decimal precision
  currentSample.averageLight = (float)lightSum / readingCount;
  currentSample.minLight = minLight;
  currentSample.maxLight = maxLight;
  currentSample.readingCount = readingCount;
}

// ==================== SAVE SAMPLE ====================

void requestSampleSave() {

  // Queue completed sample without blocking ControllerTask
  if (xQueueSend(qSamples, &currentSample, 0) != pdPASS) {
    systemState = READY;
    showMessage("Save failed", "Queue full");
    return;
  }

  // Remain in SAVING until LoggerTask responds
  systemState = SAVING;

  // Unblock LoggerTask with save request
  xTaskNotify(loggerTaskHandle, LOGGER_SAVE_REQUEST, eSetValueWithOverwrite);
}
