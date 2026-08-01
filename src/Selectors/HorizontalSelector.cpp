#include "HorizontalSelector.h"

HorizontalSelector::HorizontalSelector(
    IDeviceView& display,
    IInput& input,
    IUtilityService& utilityService)
    : display(display), input(input), utilityService(utilityService) {}

int HorizontalSelector::select(
    const std::string& title,
    const std::vector<std::string>& options,
    const std::string& description1,
    const std::string& description2,
    uint32_t timeoutMs,
    int defaultIndex) {

    int currentIndex = defaultIndex;
    int lastIndex = -1;

    display.topBar(title, false, false);

    if (timeoutMs == 0) {
        while (true) {
            if (lastIndex != currentIndex) {
                display.horizontalSelection(options, currentIndex, description1, description2);
                lastIndex = currentIndex;
            }

            char key = input.handler();

            switch (key) {
                case KEY_ARROW_LEFT:
                    currentIndex = (currentIndex > 0) ? currentIndex - 1 : options.size() - 1;
                    break;
                 case KEY_ARROW_RIGHT:
                #if !defined(DEVICE_TDISPLAYS3)
                   currentIndex = (currentIndex < options.size() - 1) ? currentIndex + 1 : 0;
                    break;
                case KEY_OK:
                #endif

                    return currentIndex;
                default:
                    break;
            }
        }
    }

    // Timed version: returns defaultIndex if the user makes no selection.
    // Navigation resets the timer so the user has time to reach the desired option.
    const uint32_t start = utilityService.nowMs();
    uint32_t lastActivity = start;
    while (true) {
        if (lastIndex != currentIndex) {
            display.horizontalSelection(options, currentIndex, description1, description2);
            lastIndex = currentIndex;
        }

        char key = input.readChar();
        if (key != KEY_NONE) {
            lastActivity = utilityService.nowMs();

            switch (key) {
                case KEY_ARROW_LEFT:
                    currentIndex = (currentIndex > 0) ? currentIndex - 1 : options.size() - 1;
                    break;
                case KEY_ARROW_RIGHT:
                #if !defined(DEVICE_TDISPLAYS3)
                    currentIndex = (currentIndex < options.size() - 1) ? currentIndex + 1 : 0;
                    break;
                case KEY_OK:
                #endif
                    return currentIndex;
                default:
                    break;
            }
        }

        if (utilityService.nowMs() - lastActivity >= timeoutMs) {
            return defaultIndex;
        }

        utilityService.sleepMs(10);
    }
}

int HorizontalSelector::selectHeadless() {
    std::vector<std::string> options = {
        TerminalTypeEnumMapper::toString(TerminalTypeEnum::WiFiClient),
        TerminalTypeEnumMapper::toString(TerminalTypeEnum::WiFiAp),
        TerminalTypeEnumMapper::toString(TerminalTypeEnum::SerialPort),
    };

    int selected = 2;  // default: Serial
    const unsigned long longPressMs = 800;

    display.topBar("ESP32 BIT PIRATE", false, false);
    display.horizontalSelection(
        options,
        selected,
        "Terminal auto-select",
        "Short press: CONNECT  Long press: HOTSPOT"
    );

    // 3 sec window:
    // - no input: Serial
    // - short press: WiFi Connect
    // - long press: WiFi Hotspot
    const uint32_t timeout = utilityService.nowMs() + 3000;
    while (utilityService.nowMs() < timeout) {
        char c = input.readChar();
        if (c == KEY_OK) {
            const uint32_t pressStart = utilityService.nowMs();
            while (input.readChar() == KEY_OK) {
                if (utilityService.nowMs() - pressStart >= longPressMs) {
                    selected = 1; // WiFi Hotspot
                    display.horizontalSelection(
                        options,
                        selected,
                        "Terminal selected",
                        "Starting hotspot..."
                    );
                    utilityService.sleepMs(250);
                    return selected;
                }
                utilityService.sleepMs(10);
            }

            selected = 0; // WiFi Connect
            display.horizontalSelection(
                options,
                selected,
                "Terminal selected",
                "Connecting to WiFi..."
            );
            utilityService.sleepMs(250);
            break;
        }
        utilityService.sleepMs(10);
    }

    return selected;
}
