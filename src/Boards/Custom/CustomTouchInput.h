#pragma once

#if defined(DEVICE_CUSTOM) && defined(CUSTOM_TOUCH_DRIVER_FT5X06)

#include "Interfaces/IInput.h"
#include "Boards/Custom/CustomBoardConfig.h"
#include <LovyanGFX.hpp>
#include <lgfx/v1/touch/Touch_FT5x06.hpp>
#include <Arduino.h>

// Touch input wrapper for custom boards that use an FT5x06 / FT63x6
// capacitive controller (e.g. the Hosyond ESP32-S3 2.8" touchscreen module).
//
// Preserves the existing IInput API:
//   - left third of the screen  -> KEY_ARROW_LEFT
//   - right third of the screen -> KEY_ARROW_RIGHT
//   - center third of the screen -> KEY_OK
//   - the physical button (usually GPIO0) -> KEY_OK on release
//
// One event is generated per completed tap. The touch controller is wired to
// a dedicated I2C controller so it remains independent of the target-facing
// Bit Pirate I2C service.
class CustomTouchInput final : public IInput {
public:
    explicit CustomTouchInput(void* screen);

    char handler() override;
    char readChar() override;
    void waitPress(uint32_t timeoutMs) override;

private:
    void* _screen;
    lgfx::Touch_FT5x06 _touch;

    bool _touchActive = false;
    bool _buttonPressed = false;
    int16_t _lastX = 0;
    int16_t _lastY = 0;
    unsigned long _pressStart = 0;

    static constexpr uint32_t MIN_TAP_MS = 50;
    static constexpr uint32_t POLL_MS = 5;

    char mapButton();
    char pollTouch();
    char coordinateToKey(int16_t x, int16_t y) const;
};

#endif // DEVICE_CUSTOM && CUSTOM_TOUCH_DRIVER_FT5X06
