/**
 * FirmwareUpdater.cpp
 *
 * Simple wrapper around ESP32 Update library
 */

#include "FirmwareUpdater.h"

// Initialize static variable
String FirmwareUpdater::lastError = "";

bool FirmwareUpdater::start(size_t size) {
    Serial.printf("OTA: Starting update, size: %u bytes\n", size);

    // Validate size is reasonable
    if (size == 0 || size > 3145728) {  // Max 3MB
        FirmwareUpdater::lastError = "Invalid firmware size";
        return false;
    }

    // Begin update
    if (!Update.begin(size, U_FLASH)) {
        FirmwareUpdater::lastError = "Failed to start update";
        Serial.printf("OTA: Update.begin() failed, error: %d\n", Update.getError());
        return false;
    }

    Serial.println("OTA: Update started successfully");
    return true;
}

size_t FirmwareUpdater::write(const uint8_t* data, size_t len) {
    if (len == 0) return 0;

    size_t written = Update.write((uint8_t*)data, len);

    if (written != len) {
        FirmwareUpdater::lastError = "Write failed";
        Serial.printf("OTA: Write error - wrote %u of %u bytes\n", written, len);
    }

    return written;
}

bool FirmwareUpdater::finish() {
    Serial.println("OTA: Finalizing update...");

    if (!Update.end(true)) {  // true = verify
        FirmwareUpdater::lastError = "Validation failed";
        Serial.printf("OTA: Validation failed, error: %d\n", Update.getError());
        return false;
    }

    Serial.println("OTA: ✓ Update complete and verified");
    return true;
}
