#include "LightEngine.h"
#include <algorithm>
#include <vector>

namespace lighting {
namespace {
// The 18-cell result needs another 14 cells on each side for indirect
// light. Three complete chunks plus opaque sentinels simplify indexing.
constexpr int side = 50, plane = side*side;
constexpr int offsets[] = {1,-1,side,-side,plane,-plane};
struct Cell {
    Light light;
    uint8_t loss = 15;
    uint8_t limit = 0;
};

void spread(Cell* cells, std::vector<int>& queue) {
    auto push = [&](int i) {
        Light src = cells[i].light;
        if (!src.value) return;
        for (int delta : offsets) {
            Cell& dst = cells[i+delta];
            if (dst.loss == 15) continue;
            int cost = dst.loss;
            Light prev = dst.light;
            dst.light.setSky(std::max(prev.sky(),std::min<int>(dst.limit,src.sky()-cost)));
            if (src.value & 4095) {
                dst.light.setRed(std::max(prev.red(),src.red()-cost));
                dst.light.setGreen(std::max(prev.green(),src.green()-cost));
                dst.light.setBlue(std::max(prev.blue(),src.blue()-cost));
            }
            if (prev.value != dst.light.value) queue.push_back(i+delta);
        }
    };
    // Seed only direct light frontiers and emitting blocks.
    for (int i=plane; i<49*plane; ++i) {
        Light src = cells[i].light;
        if (src.value & 4095) push(i);
        else if (src.sky()>1) {
            for (int d : offsets) {
                auto& next = cells[i+d];
                if (src.sky()-next.loss > next.light.sky() && next.light.sky() < next.limit) {
                    push(i);
                    break;
                }
            }
        }
    }
    for (size_t head=0; head<queue.size(); ++head) push(queue[head]);
}
}

std::unique_ptr<LightVolume> LightEngine::solve(int cx,int cy,int cz,
                                               const WorldLightingSettings& settings) {
    thread_local std::vector<Cell> cells(side*plane);
    thread_local std::vector<int> queue;
    queue.clear();
    const int bottom = (cy-1)*16, top = bottom+47;
    int limits[48];
    for (int y=0; y<48; ++y) limits[y] = skyLimit(settings,bottom+y);
    const int source = settings.sunlightHeight;
    const int start = std::clamp(source,bottom,top);
    const bool dark = top <= settings.darknessHeight || bottom >= settings.spaceHeight;
    for (int dz=-1; dz<=1; ++dz) for (int dx=-1; dx<=1; ++dx) {
        auto col = heights.snapshot(cx+dx,cz+dz,cy,settings);
        const Column::Segment* layers[3]{};
        for (int j=0;j<3;++j) {
            auto it = col->overrides.find(cy+j-1);
            if (it != col->overrides.end()) layers[j] = &it->second.cells;
        }
        for (int i=0; i<256; ++i) {
            int pos = (17+dz*16+i/16)*side + 17+dx*16+i%16;
            int incoming = dark ? 0 : col->incoming(i,start,source);
            auto ray = [&](int from,int step,int level) {
                for (int y=from; y>=bottom && y<=top; y+=step) {
                    int h = y-bottom;
                    BlockLighting material;
                    if (auto layer = layers[h/16]) material = (*layer)[(h%16)*256+i];
                    else if (y > col->ground[i]) material.absorption = y<64 ? 2 : 0;
                    level = std::max(0,level-material.absorption);
                    Cell& cell = cells[pos+(h+1)*plane];
                    cell.light = material.emission;
                    cell.limit = uint8_t(limits[h]);
                    cell.loss = std::max<uint8_t>(1,material.absorption);
                    cell.light.setSky(std::min(level,limits[h]));
                    if (y==start) incoming = level;
                }
            };
            ray(start,-1,incoming);
            ray(start+1,1,incoming);
        }
    }
    spread(cells.data(),queue);
    auto result = std::make_unique<LightVolume>();
    for (int y=0; y<18; ++y) for (int z=0; z<18; ++z) for (int x=0; x<18; ++x)
        (*result)[(y*18+z)*18+x] = cells[(y+16)*plane+(z+16)*side+x+16].light;
    return result;
}
}
