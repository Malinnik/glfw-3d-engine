#include "HeightMap.h"
#include "world/generation.h"
#include <algorithm>
#include <cmath>

namespace lighting {
int skyLimit(const WorldLightingSettings& s, int y) {
    auto smooth = [](int a, int b, int y) {
        float t = std::clamp(float(y-a)/(b-a), 0.f, 1.f);
        return t*t*(3.f-2.f*t);
    };
    return int(std::round(15 * smooth(s.darknessHeight,s.darknessStart,y)
                          * (1-smooth(s.sunlightHeight,s.spaceHeight,y))));
}

// Light arriving just before y. Skip entire procedural runs of air or
// water and stop at the first opaque cell, even in an unloaded segment.
int Column::incoming(int i, int y, int source) const {
    if (source == y) return 15;
    int step = source < y ? 1 : -1;
    int level = 15;
    while (source != y && level > 0) {
        int cy = source >> 4;
        int end = step > 0 ? std::min(y,cy*16+16) : std::max(y,cy*16-1);
        auto it = overrides.find(cy);
        if (it == overrides.end()) {
            int lo = std::min(source,end-step);
            if (lo <= ground[i]) return 0;
            level -= 2 * std::clamp(64-lo,0,std::abs(end-source));
            source = end;
        } else if (std::abs(end-source) == 16) {
            level -= it->second.absorption[i];
            source = end;
        } else {
            while (source != end && level > 0) {
                level -= it->second.cells[(source & 15)*256+i].absorption;
                source += step;
            }
        }
    }
    return std::max(0,level);
}

// Derived data only. A missing or stale entry is rebuilt from block ids.
void HeightMap::loadCache() {
    std::ifstream in(files->root()/"columns.v1",std::ios::binary);
    std::array<int,3> key;
    Summary summary{};
    while (in.read(reinterpret_cast<char*>(key.data()),sizeof(key)) &&
           in.read(reinterpret_cast<char*>(&summary),sizeof(summary)))
        cache.emplace(key,summary);
}

void HeightMap::saveCache() {
    std::lock_guard lock(mutex);
    std::ofstream out(files->root()/"columns.v1",std::ios::binary);
    for (auto& [key,summary] : cache) {
        out.write(reinterpret_cast<const char*>(key.data()),sizeof(key));
        out.write(reinterpret_cast<const char*>(&summary),sizeof(summary));
    }
}

void HeightMap::invalidate(int x, int z) {
    std::lock_guard lock(mutex);
    columns.erase({x,z});
    ++epoch;
}

std::shared_ptr<const Column> HeightMap::snapshot(int x, int z, int cy,
                                                 const WorldLightingSettings& s) {
    int first = cy-1, last = cy+1;
    if (last*16+15 >= s.darknessHeight && first*16 <= s.spaceHeight) {
        first = std::min(first,s.darknessHeight >> 4);
        last = std::max(last,s.spaceHeight >> 4);
    }
    uint64_t version;
    {
        std::lock_guard lock(mutex);
        auto it = columns.find({x,z});
        if (it != columns.end() && it->second->first <= first && it->second->last >= last)
            return it->second;
        version = epoch;
    }
    auto col = std::make_shared<Column>();
    col->first = first;
    col->last = last;
    for (int i=0; i<256; ++i)
        col->ground[i] = int(std::floor(WorldGenerator::getTerrainHeight(x*16+i%16,z*16+i/16)));
    unsigned ids[4096];
    for (int y=first; files && y<=last; ++y) {
        if (!files->getChunk(x,y,z,reinterpret_cast<char*>(ids))) continue;
        auto& segment = col->overrides[y];
        uint64_t signature = 14695981039346656037ull;
        for (int i=0; i<4096; ++i) {
            if (auto block = blocks::get(ids[i])) segment.cells[i] = block->lighting;
            signature = (signature ^ segment.cells[i].absorption) * 1099511628211ull;
        }
        std::lock_guard lock(mutex);
        auto& summary = cache[{x,y,z}];
        if (summary.signature != signature) {
            summary.signature = signature;
            summary.loss.fill(0);
            for (int i=0; i<4096; ++i) {
                auto& loss = summary.loss[i%256];
                loss = uint8_t(std::min(15,loss+segment.cells[i].absorption));
            }
        }
        segment.absorption = summary.loss;
    }
    std::lock_guard lock(mutex);
    if (epoch == version) {
        if (columns.size() >= 2048) columns.clear();
        columns[{x,z}] = col;
    }
    return col;
}
}
