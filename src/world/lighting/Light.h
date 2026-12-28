#pragma once
#include <cstdint>
#include <array>

struct Light {
    uint16_t value = 0;
    constexpr int sky() const { return value >> 12; }
    constexpr int red() const { return (value >> 8) & 15; }
    constexpr int green() const { return (value >> 4) & 15; }
    constexpr int blue() const { return value & 15; }
    constexpr void setSky(int v) { value = (value & 4095) | ((v & 15) << 12); }
    constexpr void setRed(int v) { value = (value & 0xf0ff) | ((v & 15) << 8); }
    constexpr void setGreen(int v) { value = (value & 0xff0f) | ((v & 15) << 4); }
    constexpr void setBlue(int v) { value = (value & 0xfff0) | (v & 15); }
};
static_assert(sizeof(Light) == 2);

// CPU and GPU use x + 18*(z + 18*y), including a one-cell border.
using LightVolume = std::array<Light, 18*18*18>;

struct BlockLighting {
    Light emission{};
    uint8_t absorption = 15;
    bool transparent() const { return absorption < 15; }
};

struct WorldLightingSettings {
    int sunlightHeight = 256;
    int spaceHeight = 512;
    int darknessStart = -128;
    int darknessHeight = -256;
    float dayDuration = 1200;
    float nightBrightness = .08f;

    bool valid() const {
        return darknessHeight >= -4096 && spaceHeight <= 4096 &&
            darknessHeight < darknessStart && darknessStart < sunlightHeight &&
            sunlightHeight < spaceHeight && dayDuration >= 1 && dayDuration <= 86400 &&
            nightBrightness >= 0 && nightBrightness <= 1;
    }
};
