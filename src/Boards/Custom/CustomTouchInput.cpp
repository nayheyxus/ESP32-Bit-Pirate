#if defined(DEVICE_CUSTOM) && defined(CUSTOM_TOUCH_DRIVER_FT5X06)

#include "Boards/Custom/CustomTouchInput.h"
#include "Data/InputKeys.h"

// Compile-time defaults. These can be overridden from platformio.ini for other
// FT5x06-based custom boards.
#ifndef CUSTOM_TOUCH_I2C_PORT
  #define CUSTOM_TOUCH_I2C_PORT 1   // I2C_NUM_1, independent of target I2C
#endif
#ifndef CUSTOM_TOUCH_SDA
  #define CUSTOM_TOUCH_SDA 16
#endif
#ifndef CUSTOM_TOUCH_SCL
  #define CUSTOM_TOUCH_SCL 15
#endif
#ifndef CUSTOM_TOUCH_INT
  #define CUSTOM_TOUCH_INT 17
#endif
#ifndef CUSTOM_TOUCH_RST
  #define CUSTOM_TOUCH_RST 18
#endif
#ifndef CUSTOM_TOUCH_I2C_ADDR
  #define CUSTOM_TOUCH_I2C_ADDR 0x38
#endif
#ifndef CUSTOM_TOUCH_FREQ
  #define CUSTOM_TOUCH_FREQ 400000
#endif

CustomTouchInput::CustomTouchInput(void* screen)
    : _screen(screen) {
#if CUSTOM_INPUT_BUTTON_PIN >= 0
  #if CUSTOM_INPUT_BUTTON_PULLUP
    pinMode(CUSTOM_INPUT_BUTTON_PIN, INPUT_PULLUP);
  #else
    pinMode(CUSTOM_INPUT_BUTTON_PIN, INPUT);
  #endif
#endif

    auto cfg = _touch.config();
    cfg.i2c_port = CUSTOM_TOUCH_I2C_PORT;
    cfg.pin_sda = CUSTOM_TOUCH_SDA;
    cfg.pin_scl = CUSTOM_TOUCH_SCL;
    cfg.pin_int = CUSTOM_TOUCH_INT;
    cfg.pin_rst = CUSTOM_TOUCH_RST;
    cfg.i2c_addr = CUSTOM_TOUCH_I2C_ADDR;
    cfg.freq = CUSTOM_TOUCH_FREQ;
    cfg.bus_shared = false;       // Touch I2C is separate from the display SPI bus
    cfg.offset_rotation = 0;      // Use the panel's own rotation transform
    _touch.config(cfg);

    auto* tft = static_cast<lgfx::LGFX_Device*>(_screen);
    if (tft != nullptr && tft->panel() != nullptr) {
        tft->panel()->setTouch(&_touch);
    }
}

char CustomTouchInput::mapButton() {
#if CUSTOM_INPUT_BUTTON_PIN >= 0
    const int state = digitalRead(CUSTOM_INPUT_BUTTON_PIN);
    const bool pressed = CUSTOM_INPUT_BUTTON_ACTIVE_LOW
        ? (state == LOW)
        : (state == HIGH);
    return pressed ? KEY_OK : KEY_NONE;
#else
    return KEY_NONE;
#endif
}

char CustomTouchInput::coordinateToKey(int16_t x, int16_t y) const {
    auto* tft = static_cast<lgfx::LGFX_Device*>(_screen);
    if (tft == nullptr) {
        return KEY_NONE;
    }

    const int16_t width = tft->width();
    (void)y; // Horizontal thirds are sufficient for the current UI

    if (width <= 0) {
        return KEY_NONE;
    }

    if (x < width / 3) {
        return KEY_ARROW_LEFT;
    }
    if (x >= (width * 2) / 3) {
        return KEY_ARROW_RIGHT;
    }
    return KEY_OK;
}

char CustomTouchInput::pollTouch() {
    auto* tft = static_cast<lgfx::LGFX_Device*>(_screen);
    if (tft == nullptr) {
        return KEY_NONE;
    }

    lgfx::touch_point_t tp;
    uint_fast8_t count = tft->getTouch(&tp, 1);

    if (count > 0) {
        if (!_touchActive) {
            _touchActive = true;
            _pressStart = millis();
            _lastX = tp.x;
            _lastY = tp.y;

#ifdef CUSTOM_TOUCH_DEBUG
            Serial.printf("[TOUCH] press x=%d y=%d\n", tp.x, tp.y);
#endif
        } else {
            _lastX = tp.x;
            _lastY = tp.y;
        }
        return KEY_NONE;
    }

    if (_touchActive) {
        _touchActive = false;
        const unsigned long duration = millis() - _pressStart;
        const int16_t x = _lastX;
        const int16_t y = _lastY;

        if (duration >= MIN_TAP_MS) {
            char key = coordinateToKey(x, y);
#ifdef CUSTOM_TOUCH_DEBUG
            Serial.printf("[TOUCH] release x=%d y=%d dur=%lu key=%d\n",
                          x, y, duration, (int)key);
#endif
            return key;
        }
    }

    return KEY_NONE;
}

char CustomTouchInput::readChar() {
    // Physical button edge detection so holding it does not auto-repeat.
    char buttonKey = KEY_NONE;
    const bool buttonNow = (mapButton() != KEY_NONE);
    if (buttonNow && !_buttonPressed) {
        _buttonPressed = true;
    } else if (!buttonNow && _buttonPressed) {
        _buttonPressed = false;
        buttonKey = KEY_OK;
    }

    char touchKey = pollTouch();
    if (touchKey != KEY_NONE) {
        return touchKey;
    }
    return buttonKey;
}

char CustomTouchInput::handler() {
    while (true) {
        char c = readChar();
        if (c != KEY_NONE) {
            return c;
        }
        delay(POLL_MS);
    }
}

void CustomTouchInput::waitPress(uint32_t timeoutMs) {
    const uint32_t start = millis();
    while (true) {
        if (readChar() != KEY_NONE) {
            return;
        }
        if (timeoutMs > 0 && (millis() - start) >= timeoutMs) {
            return;
        }
        delay(POLL_MS);
    }
}

#endif // DEVICE_CUSTOM && CUSTOM_TOUCH_DRIVER_FT5X06
