#pragma once

#include <stdint.h>

namespace aquarium {

constexpr int Size = 240;

struct Orientation {
    uint8_t turns;
    bool mirror;
};

bool begin(uint32_t timeMs);
uint16_t* render(uint32_t timeMs, Orientation orientation, bool calibration);

}  // namespace aquarium
