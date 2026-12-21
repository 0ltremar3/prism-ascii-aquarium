#include <Adafruit_ST7789.h>
#include <Arduino.h>
#include <Preferences.h>
#include <SPI.h>

#include "scene.h"

namespace {

constexpr int ClockPin = 21;
constexpr int DataPin = 47;
constexpr int ResetPin = 45;
constexpr int CommandPin = 40;
constexpr int ChipSelectPin = 41;
constexpr int BacklightPin = 42;
constexpr int FramePeriodMs = 50;
constexpr uint32_t SpiHz = 24000000;
constexpr int Pixels = aquarium::Size * aquarium::Size;
constexpr aquarium::Orientation DefaultOrientation{1, false};

class Panel : public Adafruit_ST7789 {
public:
    Panel() : Adafruit_ST7789(&SPI, ChipSelectPin, CommandPin, ResetPin) {}

    void setRowOffset(bool alternate) {
        // The library's default rotation is fixed. All orientation changes happen in the renderer.
        _ystart = alternate ? 0 : 80;
    }

    void setBgr(bool bgr) {
        uint8_t access = ST77XX_MADCTL_MX | ST77XX_MADCTL_MY;
        if (bgr) access |= 0x08;  // MADCTL BGR bit
        sendCommand(ST77XX_MADCTL, &access, 1);
    }
};

Panel panel;
Preferences settings;
aquarium::Orientation orientation = DefaultOrientation;
bool alternateOffset = false;
bool inverted = true;
bool bgr = false;
bool calibration = false;
bool preferencesReady = false;
bool redraw = true;
bool sceneReady = false;
uint32_t lastFrame = 0;
uint32_t framesSent = 0;
uint32_t lastTransferUs = 0;

uint8_t orientationSetting() {
    return orientation.turns | (orientation.mirror ? 4 : 0);
}

void status(Print& out) {
    out.printf("Prism Aquarium | ST7789 240x240 | mode=%s rotation=%u mirror=%u "
               "calibration=%u row=%u inversion=%u bgr=%u scene=%u frames=%lu spi_us=%lu\r\n",
               orientation.mirror ? "prism" : "direct", orientation.turns * 90u,
               unsigned(orientation.mirror), unsigned(calibration), alternateOffset ? 0u : 80u,
               unsigned(inverted), unsigned(bgr), unsigned(sceneReady), static_cast<unsigned long>(framesSent),
               static_cast<unsigned long>(lastTransferUs));
}

void draw(uint32_t now) {
    if (!sceneReady) return;
    uint16_t* framebuffer = aquarium::render(now, orientation, calibration);
    uint32_t started = micros();
    panel.startWrite();
    panel.setAddrWindow(0, 0, aquarium::Size, aquarium::Size);
    panel.writePixels(framebuffer, Pixels, true, true);
    panel.endWrite();
    lastTransferUs = micros() - started;
    ++framesSent;
    redraw = false;
}

void handleSerial(Stream& port) {
    while (port.available()) {
        int command = port.read();
        if (command == '\r' || command == '\n') continue;

        uint8_t oldOrientation = orientationSetting();
        switch (command) {
            case 'p': orientation.mirror = true; break;
            case 'd': orientation.mirror = false; break;
            case 'r': orientation.turns = (orientation.turns + 1) % 4; break;
            case 'm':
                // The renderer mirrors after rotation. On odd turns, flip its other screen axis.
                orientation.mirror = !orientation.mirror;
                if (orientation.turns % 2 != 0) {
                    orientation.turns = (orientation.turns + 2) % 4;
                }
                break;
            case 't': calibration = !calibration; break;
            case 'y':
                alternateOffset = !alternateOffset;
                panel.setRowOffset(alternateOffset);
                if (preferencesReady) settings.putBool("alternate-row", alternateOffset);
                break;
            case 'i':
                inverted = !inverted;
                panel.invertDisplay(inverted);
                if (preferencesReady) settings.putBool("inverted", inverted);
                break;
            case 'c':
                bgr = !bgr;
                panel.setBgr(bgr);
                if (preferencesReady) settings.putBool("bgr", bgr);
                break;
            case '?':
                status(port);
                continue;
            default:
                port.println("m mirror scene / r rotate / t test / p mirror panel / d unmirror panel / y row / i invert / c RGB-BGR / ? status");
                continue;
        }
        uint8_t newOrientation = orientationSetting();
        if (preferencesReady && newOrientation != oldOrientation) {
            settings.putUChar("orientation", newOrientation);
        }
        redraw = true;
        status(port);
    }
}

}  // namespace

void setup() {
    Serial.begin(115200);
    Serial0.begin(115200);
    preferencesReady = settings.begin("prism-aquarium", false);
    if (preferencesReady) {
        uint8_t saved = settings.getUChar("orientation", orientationSetting());
        orientation = {uint8_t(saved & 3), bool(saved & 4)};
        alternateOffset = settings.getBool("alternate-row", false);
        inverted = settings.getBool("inverted", true);
        bgr = settings.getBool("bgr", false);
    }

    pinMode(BacklightPin, OUTPUT);
    digitalWrite(BacklightPin, LOW);
    SPI.begin(ClockPin, -1, DataPin, ChipSelectPin);
    panel.init(aquarium::Size, aquarium::Size);
    panel.setSPISpeed(SpiHz);
    panel.setRowOffset(alternateOffset);
    panel.setBgr(bgr);
    panel.invertDisplay(inverted);
    lastFrame = millis();
    sceneReady = aquarium::begin(lastFrame);
    draw(lastFrame);
    digitalWrite(BacklightPin, HIGH);
    status(Serial0);
}

void loop() {
    handleSerial(Serial);
    handleSerial(Serial0);
    uint32_t now = millis();
    if (redraw || (!calibration && now - lastFrame >= FramePeriodMs)) {
        lastFrame = now;
        draw(now);
    }
    delay(1);
}
