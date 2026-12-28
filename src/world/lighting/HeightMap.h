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
    struct Layer {
        Segment cells;
        std::array<uint8_t,256> absorption{};
    };
    std::map<int, Layer> overrides;
    int first, last;
    int incoming(int index, int y, int source) const;
};

class HeightMap {
    WorldFiles* files;
    std::mutex mutex;
    std::map<std::pair<int,int>, std::shared_ptr<const Column>> columns;
    uint64_t epoch = 0;
    struct Summary {
        uint64_t signature = 0;
        std::array<uint8_t,256> loss;
    };
    std::map<std::array<int,3>,Summary> cache;
public:
    explicit HeightMap(WorldFiles* files) : files(files) {}
    std::shared_ptr<const Column> snapshot(int x, int z, int cy, const WorldLightingSettings&);
    void invalidate(int x, int z);
    void loadCache();
    void saveCache();
};
}
