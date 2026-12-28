#pragma once
#include "world/lighting/Light.h"

class LightTexture {
    unsigned id = 0;
public:
    LightTexture() = default;
    LightTexture(const LightTexture&) = delete;
    ~LightTexture();
    void reset();
    bool allocated() const { return id != 0; }
    void bind(const LightVolume&, bool dirty);
};
