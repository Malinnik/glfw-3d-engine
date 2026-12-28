#pragma once
#include "HeightMap.h"

namespace lighting {
// Each job replaces the affected light volume from immutable sources.
// Removal never subtracts another emitter's contribution.
class LightEngine {
    HeightMap heights;
public:
    explicit LightEngine(WorldFiles* files) : heights(files) {}
    void loadCache() { heights.loadCache(); }
    void saveCache() { heights.saveCache(); }
    void invalidate(int x, int z) { heights.invalidate(x,z); }
    std::unique_ptr<LightVolume> solve(int cx,int cy,int cz,const WorldLightingSettings&);
};
}
