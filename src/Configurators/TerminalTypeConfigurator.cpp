#include "Configurators/TerminalTypeConfigurator.h"

TerminalTypeConfigurator::TerminalTypeConfigurator(HorizontalSelector& selector)
    : selector(selector) {}

TerminalTypeEnum TerminalTypeConfigurator::configure() {
    std::vector<std::string> options = {
        TerminalTypeEnumMapper::toString(TerminalTypeEnum::WiFiClient),
        TerminalTypeEnumMapper::toString(TerminalTypeEnum::WiFiAp),
        TerminalTypeEnumMapper::toString(TerminalTypeEnum::SerialPort),
        #ifdef DEVICE_CARDPUTER
            TerminalTypeEnumMapper::toString(TerminalTypeEnum::Standalone),
        #endif
    };

    int selected = 2; // Serial

    #if defined(DEVICE_CUSTOM) && defined(CUSTOM_TOUCH_DRIVER_FT5X06)
        // Hosyond-style custom boards have a touchscreen, so use the visible
        // horizontal selector. Default to USB Serial after 30 s if untouched.
        // The long timeout is needed because a held touch only produces an
        // event on release, so the selector must not expire while the user is
        // still touching the screen.
        selected = selector.select(
            "ESP32 BIT PIRATE",
            options,
            "Select terminal type",
            "Left/Right move, OK selects",
            30000,
            2
        );
    #elif defined(DEVICE_M5STAMPS3) || defined(DEVICE_S3DEVKIT) || defined(DEVICE_CUSTOM)
        selected = selector.selectHeadless();
    #else
        selected = selector.select(
            "ESP32 BIT PIRATE",
            options,
            "Select terminal type",
            ""
        );
    #endif

    switch (selected) {
        case 0: return TerminalTypeEnum::WiFiClient;
        case 1: return TerminalTypeEnum::WiFiAp;
        case 2: return TerminalTypeEnum::SerialPort;
        case 3: return TerminalTypeEnum::Standalone;
        default: return TerminalTypeEnum::None;
    }
}
