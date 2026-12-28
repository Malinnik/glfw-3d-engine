#pragma once

#include <thread>
#include "lighting/LightEngine.h"
#include <vector>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <atomic>
#include "world/chunk.h"
#include "files/WorldFiles.h"

struct ChunkTask {
    int x, y, z;
    std::weak_ptr<int> ticket;
};

struct LightingJob {
    ChunkTask task;
    WorldLightingSettings settings;
    std::unique_ptr<LightVolume> result;
    double elapsed = 0;
};

struct ChunkResult {
    ChunkTask task;
    unsigned int blocks[CHUNK_W * CHUNK_H * CHUNK_D];
};


class ChunkGenerator {
    public:
        ChunkGenerator(WorldFiles* worldFiles, lighting::LightEngine& lights);
        ~ChunkGenerator();

        void requestChunk(Chunk& c);
        void requestLight(Chunk& c, const WorldLightingSettings& settings);
        bool pollLight(LightingJob& job);
        std::atomic<int> pendingLights{0};

        void fetchReadyChunks(std::vector<ChunkResult>& outResults);

        void shutdown();

    private:
        void workerLoop();
        lighting::LightEngine& engine;
        std::queue<LightingJob> lightTasks, lightResults;
        WorldFiles* m_worldFiles = nullptr;

        std::vector<std::thread> m_threads;
        std::queue<ChunkTask> m_taskQueue;
        std::queue<ChunkResult> m_resultQueue;
        std::mutex m_mutex;
        std::condition_variable m_condition;
        std::atomic<bool> m_running{true};
};