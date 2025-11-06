/**
 * FirmwareUpdater.h
 *
 * Simple OTA firmware update handler using ESP32 Update library
 * Based on simplicity of ElegantOTA approach
 */

#ifndef FIRMWARE_UPDATER_H
#define FIRMWARE_UPDATER_H

#include <Arduino.h>
#include <Update.h>

class FirmwareUpdater {
public:
    /**
     * Start firmware update
     * @param size Total firmware size in bytes
     * @return true if successful
     */
    static bool start(size_t size);

    /**
     * Write firmware data to flash
     * @param data Binary firmware data pointer
     * @param len Length of data to write
     * @return Number of bytes written (0 if error)
     */
    static size_t write(const uint8_t* data, size_t len);

    /**
     * Complete firmware update
     * @return true if successful
     */
    static bool finish();

    /**
     * Get last error message
     * @return Error string
     */
    static String lastError;
};

#endif
