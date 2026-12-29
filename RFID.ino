/*
    FIELDLOG

    Developer: Matthew Valencia

    DESCRIPTION: Identifies researchers using RFID cards, prevents
    repeated card taps and sends authentication commands to ControllerTask
*/

// ==================== RFID READER TASK ====================

void RFIDReaderTask(void *pvParameters) {

    int lastResearcher = -1;
    int absentCount = 0;

    while (true) {

        int researcherID = readResearcherCard();

        processRFIDReading(researcherID, lastResearcher, absentCount);

        // Check for RFID cards every 100 ms
        vTaskDelay(pdMS_TO_TICKS(RFID_PERIOD_MS));
    }
}

// ==================== READ RESEARCHER CARD ====================

int readResearcherCard() {

    if (!detectRFIDCard()) {
        return -1;
    }

    String uid = readCardUID();

    // Halt card and end RFID encryption session
    rfid.PICC_HaltA();
    rfid.PCD_StopCrypto1();

    return findResearcherID(uid);
}

// ==================== DETECT RFID CARD ====================

bool detectRFIDCard() {

    byte buffer[2];
    byte bufferSize = sizeof(buffer);

    // Detect new and previously halted cards
    if (rfid.PICC_WakeupA(buffer, &bufferSize) != MFRC522::STATUS_OK) {
        return false;
    }

    return rfid.PICC_ReadCardSerial();
}

// ==================== READ CARD UID ====================

String readCardUID() {

    String uid = "";

    for (int i = 0; i < rfid.uid.size; i++) {

        char hexValue[3];

        // Convert each UID byte to two uppercase hexadecimal characters
        snprintf(hexValue, sizeof(hexValue), "%02X", rfid.uid.uidByte[i]);

        uid += hexValue;
    }

    return uid;
}

// ==================== FIND RESEARCHER ====================

int findResearcherID(const String &uid) {

    for (int i = 0; i < NUM_RESEARCHERS; i++) {
        if (uid == researcherUIDs[i]) {
            return i;
        }
    }

    Serial.println("Unknown RFID UID: " + uid);

    return -1;
}

// ==================== GET RESEARCHER NAME ====================

const char* getResearcherName(int researcherID) {

    if (researcherID >= 0 && researcherID < NUM_RESEARCHERS) {
        return researcherNames[researcherID];
    }

    return "No researcher";
}

// ==================== PROCESS RFID READING ====================

void processRFIDReading(int researcherID, int &lastResearcher, int &absentCount) {

    if (researcherID < 0) {

        absentCount++;

        // Allow same card to be tapped again after 3 consecutive unsuccessful readings
        if (absentCount >= 3) {
            lastResearcher = -1;
            absentCount = 3;
        }

        return;
    }

    absentCount = 0;

    // Prevent repeated commands from held RFID cards
    if (researcherID == lastResearcher) {
        return;
    }

    // Remember card only after successful queue transmission
    // Allows retry if qCommands is full
    if (sendRFIDCommand(researcherID)) {
        lastResearcher = researcherID;
    }
}

// ==================== SEND RFID COMMAND ====================

bool sendRFIDCommand(int researcherID) {

    UserCommand command = {};

    command.type = RFID_TAP;
    command.researcherID = researcherID;
    command.timestampMs = millis();

    // Queue authentication command without blocking RFIDReaderTask
    return xQueueSend(qCommands, &command, 0) == pdPASS;
}

