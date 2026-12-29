/*
    FIELDLOG

    Developer: Matthew Valencia

    DESCRIPTION: Controls LCD, LEDs and buzzer based on display
    state received from ControllerTask
*/

// ==================== DISPLAY FEEDBACK TASK ====================

void DisplayFeedbackTask(void *pvParameters) {

    DisplayState view = {};

    while (true) {

        // Read latest display state without removing it from qDisplay
        if (xQueuePeek(qDisplay, &view, 0) == pdPASS) {
            updateLCDIfChanged(view);
            updateLEDs(view);
            updateCollectionBuzzer(view);
        }

        // 250 ms delay between display updates
        vTaskDelay(pdMS_TO_TICKS(DISPLAY_PERIOD_MS));
    }
}

// ==================== CHECK LCD CHANGES ====================

void updateLCDIfChanged(const DisplayState &view) {

    static char previousLine1[17] = "";
    static char previousLine2[17] = "";

    // Avoid unnecessary LCD updates
    if (strcmp(previousLine1, view.line1) != 0 ||
        strcmp(previousLine2, view.line2) != 0) {

        // Exclusive access to shared I2C bus
        xSemaphoreTake(mutexI2C, portMAX_DELAY);

        updateLCD(view.line1, view.line2);

        xSemaphoreGive(mutexI2C);

        strcpy(previousLine1, view.line1);
        strcpy(previousLine2, view.line2);
    }
}

// ==================== UPDATE LCD ====================

void updateLCD(const char *line1, const char *line2) {

    Serial.printf("LCD: %s | %s\n", line1, line2);

    // Disable LCD backlight during standby
    if (line1[0] == '\0' && line2[0] == '\0') {

        lcd.clear();
        lcd.noBacklight();

        return;
    }

    lcd.backlight();

    printLCDLine(line1, 0);
    printLCDLine(line2, 1);
}

// ==================== PRINT LCD LINE ====================

void printLCDLine(const char *line, int row) {

    char text[17];

    // Pad or truncate text to 16 characters to prevent leftover text
    snprintf(text, sizeof(text), "%-16.16s", line);

    lcd.setCursor(0, row);
    lcd.print(text);
}

// ==================== UPDATE LEDS ====================

void updateLEDs(const DisplayState &view) {

    int redBrightness = 0;
    int greenBrightness = 0;

    switch (view.state) {

        case LOCKED:
            redBrightness = view.ledBrightness;
            break;

        case READY:
        case SAVING:
        case EXPORTING:
            greenBrightness = view.ledBrightness;
            break;

        case COLLECTING:
            // Alternate green LED every 250 ms
            if ((millis() / 250) % 2 == 0) {
                greenBrightness = view.ledBrightness;
            }
            break;

        case STANDBY:
            break;
    }

    ledcWrite(RED_LED_PIN, redBrightness);
    ledcWrite(GREEN_LED_PIN, greenBrightness);
}

// ==================== COLLECTION BUZZER ====================

void updateCollectionBuzzer(const DisplayState &view) {

    static int previousSecond = -1;

    // Disable buzzer and reset countdown tracking outside collection
    if (view.state != COLLECTING) {

        updateBuzzer(false);
        previousSecond = -1;

        return;
    }

    // Beep once per countdown second
    if (view.secondsRemaining > 0 &&
        view.secondsRemaining != previousSecond) {

        updateBuzzer(true);
    }
    else {
        updateBuzzer(false);
    }

    previousSecond = view.secondsRemaining;
}

// ==================== UPDATE BUZZER ====================

void updateBuzzer(bool enabled) {

    if (enabled) {
        ledcWriteTone(BUZZER_PIN, 2000);
    }
    else {
        ledcWriteTone(BUZZER_PIN, 0);
    }
}

