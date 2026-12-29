# FieldLog

### Real-Time Field Data Acquisition System

FieldLog is a dual-core embedded system designed to simplify environmental data collection during disaster reconnaissance.

Through my experience working at the NHERI RAPID Facility at the University of Washington, I found that collecting physical samples and manually documenting their associated information can be tedious. FieldLog explores how embedded systems can simplify this process through automated researcher identification, timestamping, environmental sensing, and data logging.

## Project Demonstration

[![FieldLog Project Demonstration](https://img.youtube.com/vi/O5d-kp7NQw8/0.jpg)](https://youtu.be/O5d-kp7NQw8)

[Watch the full demonstration on YouTube](https://youtu.be/O5d-kp7NQw8)

## Features

- RFID-based researcher identification
- Infrared remote command processing
- 50 Hz ambient light acquisition
- Automated LED brightness adjustment
- RTC date and time acquisition
- Cancellable 10-second sample collection
- LCD, LED, and buzzer feedback
- Storage of up to 100 sample records in RAM
- CSV data export through serial communication

## Hardware

- ESP32-S3
- RC522 RFID reader
- DS3231 real-time clock
- KY-022 infrared receiver
- 16×2 I2C LCD
- Photoresistor
- Red and green LEDs
- Buzzer

## System Architecture

FieldLog uses six concurrent FreeRTOS tasks distributed across two processor cores.

| Task | Core | Priority | Trigger |
|---|---|---|---|
| SensorRead | 0 | 3 | 50 Hz hardware timer |
| Logger | 0 | 1 | Event-driven |
| Controller | 1 | 3 | 10 ms |
| RFIDReader | 1 | 2 | 100 ms delay |
| IRReceiver | 1 | 2 | 64 Hz hardware timer |
| DisplayFeedback | 1 | 1 | 250 ms delay |

Inter-task communication is implemented using four queues, two binary semaphores, an I2C mutex, and direct task notifications.

## Technical Implementation

- Priority-based FreeRTOS scheduling
- Multicore task allocation
- Hardware timers and interrupt service routines
- Semaphore-based task synchronization
- Mutex-protected I2C communication
- Finite-state machine
- ADC sensor acquisition
- PWM output control
- GPIO-based performance instrumentation

## Remote Controls

| Button | Function |
|---|---|
| 1 | Collect sample |
| 2 | Export samples |
| 3 | Cancel collection |
| 4 | Display last sample |
| 5 | Display date and time |
| 6 | Display remaining storage |
| # | Toggle standby |

## Current Limitations

- Sample records are stored in volatile memory and are lost when power is removed.
- RFID identification uses predefined card UIDs rather than secure authentication.
- Environmental light measurements are raw ADC readings rather than calibrated lux measurements.

## Future Improvements

- Persistent SD card storage
- GPS location acquisition
- Additional environmental sensors
- Wireless data transfer
- Desktop application for sample visualization

**Author:** Matthew Valencia
