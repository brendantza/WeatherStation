#include "ButtonHandler.h"

/**
 * Initialize button handler with specified GPIO pin
 *
 * Configures:
 * - GPIO pin as input with internal pull-up
 * - Initial state variables
 * - Active LOW logic (button grounds the pin when pressed)
 *
 * @param pin GPIO pin number (default: 21)
 *            Configured for factory reset button on VME290
 */
void ButtonHandler::begin(uint8_t pin) {
    this->buttonPin = pin;

    // Configure pin with internal pull-up resistor
    // Button should connect pin to GND when pressed (active LOW)
    pinMode(buttonPin, INPUT_PULLUP);

    // Initialize state variables
    isPressed = false;
    longPressTriggered = false;
    resetTriggered = false;
    pressStartTime = 0;

    Serial.printf("ButtonHandler: Initialized on GPIO %d\n", buttonPin);
    Serial.println("ButtonHandler: Hold button for 5 seconds to trigger factory reset");
}

/**
 * Update button state - call in loop()
 *
 * State machine:
 * 1. NOT PRESSED -> PRESSED (falling edge)
 *    - Record press start time
 *    - Reset flags
 *
 * 2. PRESSED (holding)
 *    - Check if duration >= 5 seconds
 *    - Trigger factory reset if threshold reached
 *
 * 3. PRESSED -> NOT PRESSED (rising edge)
 *    - Log press duration
 *    - Reset state
 */
void ButtonHandler::update() {
    // Read current button state (active LOW)
    bool currentlyPressed = (digitalRead(buttonPin) == LOW);
    unsigned long now = millis();

    // State transition: Button just pressed (falling edge)
    if (currentlyPressed && !isPressed) {
        pressStartTime = now;
        isPressed = true;
        longPressTriggered = false;

        Serial.printf("ButtonHandler: Button pressed on GPIO %d\n", buttonPin);
        Serial.println("ButtonHandler: Hold for 5 seconds to factory reset...");
    }

    // State transition: Button just released (rising edge)
    else if (!currentlyPressed && isPressed) {
        isPressed = false;
        unsigned long pressDuration = now - pressStartTime;

        Serial.printf("ButtonHandler: Button released on GPIO %d after %lu ms\n", buttonPin, pressDuration);

        // If released before long press threshold
        if (!longPressTriggered) {
            Serial.println("ButtonHandler: Short press detected - no action taken");
        }
    }

    // State: Button is being held
    if (isPressed && !longPressTriggered) {
        unsigned long pressDuration = now - pressStartTime;

        // Check if long press threshold reached
        if (pressDuration >= LONG_PRESS_MS) {
            longPressTriggered = true;
            resetTriggered = true;

            Serial.println("ButtonHandler: ========================================");
            Serial.println("ButtonHandler: LONG PRESS DETECTED!");
            Serial.println("ButtonHandler: Factory reset triggered!");
            Serial.println("ButtonHandler: ========================================");
        }
        // Optionally log progress at intervals
        else if (pressDuration % 1000 == 0 && pressDuration > 0) {
            Serial.printf("ButtonHandler: Holding... %lu/%lu ms\n",
                         pressDuration, (unsigned long)LONG_PRESS_MS);
        }
    }
}

/**
 * Check if factory reset was triggered
 *
 * This is a one-shot flag that clears after reading
 * Allows main code to check once and perform reset
 *
 * @return true if reset should happen, false otherwise
 */
bool ButtonHandler::isResetTriggered() {
    bool triggered = resetTriggered;
    resetTriggered = false;  // Clear flag after reading (one-shot)
    return triggered;
}

/**
 * Get current press duration for UI feedback
 *
 * Useful for displaying progress bar:
 * - 0 ms = 0% progress
 * - 2500 ms = 50% progress
 * - 5000 ms = 100% progress (reset triggered)
 *
 * @return Duration in milliseconds if pressed, 0 if not pressed
 */
unsigned long ButtonHandler::getPressDuration() const {
    if (!isPressed) {
        return 0;
    }

    return millis() - pressStartTime;
}
