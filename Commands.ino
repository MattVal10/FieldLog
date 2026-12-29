/*
  FIELDLOG

  Developer: Matthew Valencia

  DESCRIPTION: Manages researcher authentication, standby mode,
  sample export, logger responses and temporary LCD messages
*/

// ==================== RFID AUTHENTICATION ====================

void handleRFID(int researcherID) {

  // Restrict authentication to LOCKED and READY states
  if (systemState != LOCKED && systemState != READY) {
    return;
  }

  // Sign out if same RFID card is tapped
  if (currentResearcher == researcherID) {
    currentResearcher = -1;
    systemState = LOCKED;
  }

  // Sign in or switch researchers
  else {
    currentResearcher = researcherID;
    systemState = READY;
  }

  temporaryMessage = false;
}

// ==================== STANDBY ====================

void toggleStandby() {

  if (systemState == STANDBY) {
    systemState = LOCKED;
  }
  else {
    systemState = STANDBY;
  }

  // Require authentication after leaving standby
  currentResearcher = -1;
  temporaryMessage = false;
}

// ==================== START EXPORT ====================

void startExport() {

  if (systemState != READY) {
    return;
  }

  systemState = EXPORTING;
  temporaryMessage = false;

  // Unblock LoggerTask with export request
  xTaskNotify(loggerTaskHandle, LOGGER_EXPORT_REQUEST,
              eSetValueWithOverwrite);
}

// ==================== LOGGER RESPONSE ====================

void processLoggerResponse() {

  uint32_t responseValue;

  // Check for logger notification without blocking ControllerTask
  if (xTaskNotifyWait(0, UINT32_MAX, &responseValue, 0) != pdTRUE) {
    return;
  }

  // Extract response type from bits 7-0
  LoggerResponseType response = (LoggerResponseType)(responseValue & 0xFF);

  // Extract stored sample count from bits 31-8
  sampleCount = responseValue >> 8;

  systemState = READY;

  handleLoggerResponse(response);
}

// ==================== HANDLE LOGGER RESPONSE ====================

void handleLoggerResponse(LoggerResponseType response) {

  switch (response) {

    case SAVE_SUCCESS:
      // Update last sample only after successful storage
      lastSample = currentSample;
      hasLastSample = true;
      showMessage("Sample saved", "Successfully");
      break;

    case SAVE_FAILED:
        showMessage("Save failed", "Try again");
        break;

    case EXPORT_SUCCESS:
      showMessage("Export complete", "Successfully");
      break;

    case EXPORT_FAILED:
      showMessage("Export failed", "Try again");
      break;
  }
}

// ==================== SHOW LAST SAMPLE ====================

void showLastSample() {
  if (systemState != READY) {
    return;
  }

  if (!hasLastSample) {
    showMessage("No samples", "Recorded yet");
    return;
  }

  char line1[17];
  char line2[17];

  snprintf(line1, 17, "Sample #%d", lastSample.sampleID);
  snprintf(line2, 17, "Avg: %.1f", lastSample.averageLight);

  showMessage(line1, line2);
}

// ==================== SHOW DATE AND TIME ====================

void showTime() {
  if (systemState != READY) {
    return;
  }

  // Temporary sample structure for RTC timestamp
  SampleRecord clockReading = {};

  if (!readRTC(clockReading)) {
    showMessage("RTC error", "Unavailable");
    return;
  }

  char line1[17];
  char line2[17];

  // YYYY-MM-DD
  snprintf(line1, 17, "%04d-%02d-%02d",
            clockReading.year,
            clockReading.month,
            clockReading.day);

  // HH:MM:SS
  snprintf(line2, 17, "%02d:%02d:%02d",
            clockReading.hour,
            clockReading.minute,
            clockReading.second);

  showMessage(line1, line2);
}

// ==================== SHOW REMAINING STORAGE ====================

void showStorage() {

  if (systemState != READY) {
    return;
  }

  char line2[17];

  snprintf(line2, 17, "%d / %d", MAX_SAMPLES - sampleCount, MAX_SAMPLES);

  showMessage("Storage left", line2);
}
