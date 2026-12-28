#pragma once
#include "lighting/Light.h"
#include <glm/glm.hpp>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>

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
    void load(const std::filesystem::path& root, WorldLightingSettings& settings) {
        std::ifstream in(root/"lighting.txt");
        int version;
        double phase;
        WorldLightingSettings s;
        if (in >> version >> phase >> s.sunlightHeight >> s.spaceHeight >>
            s.darknessStart >> s.darknessHeight >> s.dayDuration >> s.nightBrightness) {
            if (version==1 && phase>=0 && phase<1 && s.valid()) {
                timeOfDay = phase;
                settings = s;
            }
        }
    }
    bool save(const std::filesystem::path& root, const WorldLightingSettings& s) const {
        std::ofstream out(root/"lighting.txt");
        out << std::setprecision(17) << 1 << ' ' << timeOfDay << ' '
            << s.sunlightHeight << ' ' << s.spaceHeight << ' ' << s.darknessStart << ' '
            << s.darknessHeight << ' ' << s.dayDuration << ' ' << s.nightBrightness << '\n';
        out.close();
        return bool(out);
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
