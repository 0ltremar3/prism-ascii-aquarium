#include "scene.h"

#include <SD.h>
#include <TFT_eSPI.h>
#include <WiFi.h>
#include <XPT2046_Touchscreen.h>
#include <algorithm>

// The Arduino sketch builder would normally supply these declarations.
void endCaptureSdSession();
void restoreMainCanvasAfterSlowCapture();
uint16_t rgb565From888(int r, int g, int b);
void applyAmbientLight();
void drawButton(TFT_eSprite& sprite, int x, int y, int width, int height, const char* label,
                uint16_t foreground, uint16_t background);

#include "ascii_aquarium_240.inc"

namespace aquarium {
namespace {

uint32_t lastUpdate;

void orient(uint16_t* pixels, Orientation orientation) {
    if (orientation.turns % 2 != 0) {
        for (int y = 0; y < Size; ++y) {
            for (int x = y + 1; x < Size; ++x) {
                std::swap(pixels[y * Size + x], pixels[x * Size + y]);
            }
        }
    }
    bool flipX = orientation.turns == 1 || orientation.turns == 2;
    if (flipX != orientation.mirror) {
        for (int y = 0; y < Size; ++y) {
            std::reverse(pixels + y * Size, pixels + (y + 1) * Size);
        }
    }
    if (orientation.turns >= 2) {
        for (int y = 0; y < Size / 2; ++y) {
            std::swap_ranges(pixels + y * Size, pixels + (y + 1) * Size,
                             pixels + (Size - 1 - y) * Size);
        }
    }
}

void drawCalibration() {
    canvas.fillSprite(TFT_BLACK);
    canvas.drawRect(3, 3, Size - 6, Size - 6, TFT_WHITE);
    canvas.setTextFont(2);
    canvas.setTextSize(2);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(TFT_WHITE, TFT_BLACK);
    canvas.drawString("TOP", 120, 40);
    canvas.drawString("L", 34, 120);
    canvas.drawString("R", 206, 120);
    canvas.drawFastVLine(120, 110, 21, TFT_WHITE);
    canvas.drawFastHLine(110, 120, 21, TFT_WHITE);
    canvas.fillRect(72, 188, 24, 24, TFT_RED);
    canvas.fillRect(108, 188, 24, 24, TFT_GREEN);
    canvas.fillRect(144, 188, 24, 24, TFT_BLUE);
    canvas.setTextSize(1);
    canvas.setTextDatum(TL_DATUM);
}

void drawAquarium(uint32_t elapsed) {
    uint32_t step = std::max<uint32_t>(1, std::min<uint32_t>(50, elapsed));
    aquariumNowMs += step;
    float dt = step * 0.001f;

    serviceAutoFeed(aquariumNowMs);
    updateFlakes(dt);
    updateBubbles(dt);
    updateFish(dt);
    updateOctopus(aquariumNowMs, dt);
    updateSeahorse(aquariumNowMs, dt);
    updateSnail(aquariumNowMs, dt);
    updateJellyfish(aquariumNowMs, dt);
    if (SQUID_ENABLED) updateSquid(aquariumNowMs, dt);
    if (fishAvoidanceEnabled()) keepVisitorsSeparated();

    float time = aquariumTimeSec();
    drawBackground(canvas, time);
    drawSnail(canvas);
    drawSeaweed(canvas, time);
    drawBubbles(canvas);
    drawFlakes(canvas);
    drawFish(canvas);
    drawJellyfish(canvas);
    if (SQUID_ENABLED) drawSquid(canvas);
    drawOctopus(canvas);
    drawSeahorse(canvas);
}

}  // namespace

bool begin(uint32_t timeMs) {
    static_assert(SCREEN_W == Size && SCREEN_H == Size, "Aquarium and panel must share a square canvas");
    canvas.setColorDepth(16);
    if (canvas.createSprite(Size, Size) == nullptr) return false;

    randomSeed(esp_random());
    canvas.setTextFont(2);
    backgroundStyle = BACKGROUND_STYLE_BLACK;
    initFishMirrors();
    initFishGlyphMetrics();
    applyFishPopulation();
    spreadInitialFishLayout();
    applyBubblePopulation(true);
    lastUpdate = aquariumNowMs = timeMs;
    return true;
}

uint16_t* render(uint32_t timeMs, Orientation orientation, bool calibration) {
    if (calibration) {
        drawCalibration();
    } else {
        drawAquarium(timeMs - lastUpdate);
    }
    lastUpdate = timeMs;

    // TFT_eSprite stores RGB565 in display byte order.
    auto* pixels = static_cast<uint16_t*>(canvas.getPointer());
    orient(pixels, orientation);
    return pixels;
}

}  // namespace aquarium
