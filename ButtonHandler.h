#ifndef BUTTON_HANDLER_H
#define BUTTON_HANDLER_H

#include <Arduino.h>

/**
 * ButtonHandler - Manages factory reset button with long-press detection
 *
 * Features:
 * - Configurable GPIO pin (default: GPIO 17)
 * - Internal pull-up resistor (active LOW)
 * - 5-second long press for factory reset
 * - Software debouncing via long-press threshold
 * - Real-time press duration for UI feedback
 *
 * Usage:
 * 1. Call begin() in setup() to initialize
 * 2. Call update() in loop() to check button state
 * 3. Call isResetTriggered() to check for reset event
 * 4. Call getPressDuration() for progress bar display
 */
class ButtonHandler {
public:
    /**
     * Initialize button handler
     * @param pin GPIO pin number (default: 21, fallback: 0)
     */
    void begin(uint8_t pin = 21);

    /**
     * Update button state - call in loop()
     * Handles state transitions and long press detection
     * Must be called frequently for accurate timing
     */
    void update();

    /**
     * Check if factory reset was triggered
     * @return true if reset should happen, false otherwise
     * Note: Flag is cleared after reading (one-shot behavior)
     */
    bool isResetTriggered();

    /**
     * Get current press duration in milliseconds
     * @return Duration if button is pressed, 0 if not pressed
     * Useful for displaying progress bar (0-5000ms)
     */
    unsigned long getPressDuration() const;

private:
    uint8_t buttonPin;              // GPIO pin number
    unsigned long pressStartTime;   // Timestamp when button was pressed
    bool isPressed;                 // Current button state (pressed/released)
    bool longPressTriggered;        // Flag for long press detection
    bool resetTriggered;            // Flag for factory reset trigger

    static const uint16_t LONG_PRESS_MS = 5000;  // 5 seconds for factory reset
};

#endif
