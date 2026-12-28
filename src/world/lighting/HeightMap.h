#pragma once
#include "Light.h"
#include "files/WorldFiles.h"
#include <map>
#include <memory>
#include <mutex>

namespace lighting {
int skyLimit(const WorldLightingSettings& settings, int y);

// Only saved segments override the procedural profile. No Chunk or mesh
// allocation is needed between the receiver and the sunlight plane.
struct Column {
    std::array<int,256> ground;
    using Segment = std::array<BlockLighting,4096>;
    std::map<int, Segment> overrides;
    int first, last;
    int incoming(int index, int y, int source) const;
};

class HeightMap {
    WorldFiles* files;
    std::mutex mutex;
    std::map<std::pair<int,int>, std::shared_ptr<const Column>> columns;
    uint64_t epoch = 0;
public:
    explicit HeightMap(WorldFiles* files) : files(files) {}
    std::shared_ptr<const Column> snapshot(int x, int z, int cy, const WorldLightingSettings&);
    void invalidate(int x, int z);
};
}
