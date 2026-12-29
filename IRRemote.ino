/*
    FIELDLOG

    Developer: Matthew Valencia

    DESCRIPTION: Processes IR remote commands at 64 Hz and sends
    decoded commands to ControllerTask through qCommands
*/

// ==================== IR RECEIVER TASK ====================

void IRReceiverTask(void *pvParameters) {

    while (true) {

        // Block until IR timer ISR gives semIR (15.625 ms)
        xSemaphoreTake(semIR, portMAX_DELAY);

        CommandType decodedCommand;

        if (readIRCommand(decodedCommand)) {
            sendIRCommand(decodedCommand);
        }
    }
}

// ==================== READ IR SIGNAL ====================

bool readIRCommand(CommandType &command) {

    // Check for decoded IR signal
    if (!IrReceiver.decode()) {
        return false;
    }

    int code = IrReceiver.decodedIRData.command;

    bool repeat = IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT;

    // Resume IR reception for next command
    IrReceiver.resume();

    // Ignore repeated signals from held buttons
    if (repeat) {
        return false;
    }

    return decodeIRButton(code, command);
}

// ==================== DECODE IR BUTTON ====================

bool decodeIRButton(int code, CommandType &command) {

    switch (code) {

        case IR_BUTTON_1:
            command = COLLECT;
            break;

        case IR_BUTTON_2:
            command = EXPORT;
            break;

        case IR_BUTTON_3:
            command = CANCEL_SAMPLE;
            break;

        case IR_BUTTON_4:
            command = SHOW_LAST_SAMPLE;
            break;

        case IR_BUTTON_5:
            command = SHOW_TIME;
            break;

        case IR_BUTTON_6:
            command = SHOW_STORAGE;
            break;

        case IR_BUTTON_POWER:
            command = TOGGLE_STANDBY;
            break;

        default:
            Serial.printf("IR button code: 0x%X\n", code);
            return false;
    }

    return true;
}

// ==================== SEND IR COMMAND ====================

void sendIRCommand(CommandType decodedCommand) {

    UserCommand command = {};

    command.type = decodedCommand;

    // IR commands do not contain researcher identification
    command.researcherID = -1;
    command.timestampMs = millis();

    // Queue command without blocking. Command dropped if queue is full
    xQueueSend(qCommands, &command, 0);
}

// ==================== IR TIMER INTERRUPT ====================

void IRAM_ATTR irTimerISR() {

    BaseType_t taskWoken = pdFALSE;

    // Unblock IRReceiverTask at 64 Hz
    xSemaphoreGiveFromISR(semIR, &taskWoken);

    // Request context switch if higher priority task was unblocked
    if (taskWoken) {
        portYIELD_FROM_ISR();
    }
}

