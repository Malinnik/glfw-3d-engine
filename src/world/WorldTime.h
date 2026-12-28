#pragma once
#include "lighting/Light.h"
#include <glm/glm.hpp>
#include <cmath>

struct Daylight {
    float brightness;
    glm::vec3 sun, sky;
};

struct WorldTime {
    double timeOfDay = .5;
    bool frozen = false;
    void update(float dt, const WorldLightingSettings& settings) {
        if (!frozen) timeOfDay = std::fmod(timeOfDay + dt/settings.dayDuration,1.);
    }
    Daylight sample(const WorldLightingSettings& s, float altitude) const {
        struct Key { float hour; Daylight color; };
        const Daylight night{s.nightBrightness,{.44f,.58f,1},{.035f,.055f,.12f}};
        const Daylight noon{1,{1,1,1},{.49f,.73f,.94f}};
        const Key keys[] = {
            {0,night},
            {5,{s.nightBrightness,{.65f,.52f,1},{.18f,.15f,.34f}}},
            {6,{.40f,{1,.54f,.26f},{.97f,.53f,.34f}}},
            {8,{1,{1,.93f,.8f},{.63f,.79f,.97f}}},
            {12,noon},{16,noon},
            {18,{.40f,{1,.36f,.15f},{.94f,.35f,.23f}}},
            {20,{s.nightBrightness,{.63f,.44f,.95f},{.19f,.12f,.32f}}},
            {22,night},{24,night}
        };
        float h = float(timeOfDay*24);
        for (int i=1; i<10; ++i) {
            auto& a = keys[i-1];
            auto& b = keys[i];
            if (b.hour<h) continue;
            float t = glm::smoothstep(a.hour,b.hour,h);
            float space = glm::smoothstep(float(s.sunlightHeight),float(s.spaceHeight),altitude);
            return {glm::mix(a.color.brightness,b.color.brightness,t),
                    glm::mix(a.color.sun,b.color.sun,t),
                    glm::mix(a.color.sky,b.color.sky,t)*(1-space)};
        }
        return night;
    }
};
