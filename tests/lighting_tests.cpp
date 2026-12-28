#include "world/WorldTime.h"
#include "world/lighting/LightEngine.h"
#include "blocks/blocks.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <cstdlib>

#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#expr); std::exit(1); } } while (0)

static Light at(const LightVolume& v,int x,int y,int z) {
    return v[((y+1)*18+z+1)*18+x+1];
}

int main() {
    for (int n=0; n<65536; ++n) {
        Light a{uint16_t(n)}, b;
        b.setBlue(a.blue());
        b.setRed(a.red());
        b.setGreen(a.green());
        b.setSky(a.sky());
        CHECK(b.value==n);
    }
    WorldLightingSettings s;
    using lighting::skyLimit;
    CHECK(skyLimit(s,-256)==0 && skyLimit(s,-192)==8 && skyLimit(s,-128)==15);
    CHECK(skyLimit(s,256)==15 && skyLimit(s,384)==8 && skyLimit(s,512)==0);
    auto root = std::filesystem::temp_directory_path() /
        ("voxel-light-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(std::filesystem::create_directory(root));
    WorldTime time;
    CHECK(time.sample(s,0).brightness==1);
    time.update(600,s);
    CHECK(time.sample(s,0).brightness==s.nightBrightness);
    time.frozen=true;
    time.update(300,s);
    CHECK(time.timeOfDay==0);
    CHECK(time.save(root,s));
    WorldTime loaded;
    loaded.load(root,s);
    CHECK(loaded.timeOfDay==0);
    blocks::initializeBlocks();
    using Slab = std::array<unsigned,4096>;
    auto put = [](WorldFiles& files,int x,int y,const Slab& slab) {
        files.put(reinterpret_cast<const char*>(slab.data()),x,y,0);
    };
    {
        WorldFiles files(root.string(),1024);
        lighting::LightEngine engine(&files);
        Slab slab{};
        const int center = (8*16+8)*16;
        auto red = blocks::NAME_TO_ID.at("lamp_red");
        auto blue = blocks::NAME_TO_ID.at("lamp_blue");
        auto green = blocks::NAME_TO_ID.at("lamp_green");
        slab[center+15]=red;
        put(files,-1,10,slab);
        slab.fill(0);
        slab[center+1]=blue;
        slab[center+16]=green;
        put(files,0,10,slab);
        auto a = engine.solve(-1,10,0,s);
        auto b = engine.solve(0,10,0,s);
        auto mixed = at(*b,0,8,8);
        CHECK(mixed.sky()==15 && mixed.red()==14 && mixed.green()==14 && mixed.blue()==14);
        for (int y=0;y<16;++y) for (int z=0;z<16;++z)
            CHECK(at(*a,16,y,z).value==at(*b,0,y,z).value);
        slab.fill(0);
        put(files,-1,10,slab);
        engine.invalidate(-1,0);
        auto after = engine.solve(0,10,0,s);
        auto remaining = at(*after,0,8,8);
        CHECK(remaining.red()==0 && remaining.green()==14 && remaining.blue()==14);
        lighting::LightEngine fresh(&files);
        auto reference = fresh.solve(0,10,0,s);
        for (size_t i=0;i<after->size();++i) CHECK((*reference)[i].value==(*after)[i].value);

        // One-cell vertical shaft extending from daylight into the dark zone.
        slab.fill(blocks::COBBLESTONE_BLOCK->id);
        for (int y=0;y<16;++y) slab[y*256+8*16+8]=0;
        for (int y=-17;y<=10;++y) put(files,0,y,slab);
        engine.invalidate(0,0);
        for (int y : {-16,-12,-8,0})
            CHECK(at(*engine.solve(0,y,0,s),8,0,8).sky()==skyLimit(s,y*16));
        // A roof five chunks above the receiver must survive reload.
        slab.fill(blocks::COBBLESTONE_BLOCK->id);
        put(files,0,12,slab);
        engine.invalidate(0,0);
        CHECK(at(*engine.solve(0,7,0,s),8,0,8).sky()==0);
        slab.fill(0);
        slab[center+8]=red;
        put(files,0,-63,slab);
        CHECK(at(*engine.solve(0,-63,0,s),9,8,8).red()==14);
        files.write();
        engine.saveCache();
    }
    {
        WorldFiles files(root.string(),1024);
        lighting::LightEngine engine(&files);
        engine.loadCache();
        CHECK(at(*engine.solve(0,7,0,s),8,0,8).sky()==0);
        put(files,0,12,Slab{});
        engine.invalidate(0,0);
        CHECK(at(*engine.solve(0,7,0,s),8,0,8).sky()==15);
    }
    std::filesystem::remove_all(root);
    std::puts("PASS lighting regression");
}
