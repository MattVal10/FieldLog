/*
  FIELDLOG

  Developer: Matthew Valencia

  DESCRIPTION: Determines LCD content, LED brightness and
  collection countdown based on current system state
*/

// ==================== DISPLAY STATE ====================

void updateDisplayState() {

  updateDisplayInformation();
  updateLEDBrightness();
  updateTemporaryMessage();
  updateDisplayContent();

  // Overwrite previous display state so qDisplay holds latest information
  xQueueOverwrite(qDisplay, &display);
}

// ==================== DISPLAY INFORMATION ====================

void updateDisplayInformation() {
  display.state = systemState;
  display.researcherID = currentResearcher;
  display.sampleCount = sampleCount;
  display.secondsRemaining = 0;
}

// ==================== LED BRIGHTNESS ====================

void updateLEDBrightness() {

  // Map 12-bit ADC readings to LED brightness between 15% and 100%
  display.ledBrightness = map(constrain(ambientLight, 0, 4095), 0, 4095, MIN_LED_BRIGHTNESS, MAX_LED_BRIGHTNESS);
}

// ==================== TEMPORARY LCD MESSAGE ====================

void showMessage(const char *line1, const char *line2) {
  snprintf(message1, 17, "%s", line1);
  snprintf(message2, 17, "%s", line2);

  temporaryMessage = true;
  messageStart = millis();
}

// ==================== TEMPORARY MESSAGES ====================

void updateTemporaryMessage() {

  // Clear temporary message after 3 seconds
  if (millis() - messageStart >= 3000) {
    temporaryMessage = false;
  }
}

// ==================== DISPLAY CONTENT ====================

void updateDisplayContent() {

  switch (systemState) {

    case LOCKED:
      setDisplayText("FieldLog", "Please tap RFID");
      break;

    case READY:
      displayReadyScreen();
      break;

    case COLLECTING:
      displayCollectingScreen();
      break;

    case SAVING:
      setDisplayText("Saving sample...", "Please wait");
      break;

    case EXPORTING:
      setDisplayText("Exporting data..", "Do not power off");
      break;

    case STANDBY:
      // Empty LCD text signals DisplayFeedbackTask to disable backlight
      setDisplayText("", "");
      display.ledBrightness = 0;
      break;
  }
}

// ==================== READY SCREEN ====================

void displayReadyScreen() {

  // Prioritize temporary messages over default ready screen
  if (temporaryMessage) {
    setDisplayText(message1, message2);
    return;
  }

  char line2[17];

  snprintf(line2, 17, "Ready: %d/%d", sampleCount, MAX_SAMPLES);

  setDisplayText(getResearcherName(currentResearcher), line2);
}

// ==================== COLLECTING SCREEN ====================

void displayCollectingScreen() {

  display.secondsRemaining = calculateRemainingSeconds();

  char line2[17];

  snprintf(line2, 17, "%d sec remaining", display.secondsRemaining);

  setDisplayText("Collecting...", line2);
}

// ==================== COUNTDOWN ====================

int calculateRemainingSeconds() {

  uint32_t elapsed = millis() - collectionStart;

  // Prevent unsigned integer underflow
  if (elapsed >= SAMPLE_DURATION_MS) {
    return 0;
  }

  uint32_t remaining = SAMPLE_DURATION_MS - elapsed;

  // Round up to nearest whole second
  return (remaining + 999) / 1000;
}

// ==================== LCD TEXT ====================

void setDisplayText(const char *line1, const char *line2) {

  // Update display structure without directly accessing LCD
  snprintf(display.line1, 17, "%s", line1);
  snprintf(display.line2, 17, "%s", line2);
}
