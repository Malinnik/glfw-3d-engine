#include "ChunkGenerator.h"

#include <chrono>
#include "fmt/format.h"
#include "world/generation.h"

ChunkGenerator::ChunkGenerator(WorldFiles* worldFiles, lighting::LightEngine& lights) : engine(lights), m_worldFiles(worldFiles)
{
    unsigned count = std::thread::hardware_concurrency();
    count = count > 4 ? 4 : (count > 1 ? count - 1 : 1);
    try {
        for (unsigned i = 0; i < count; ++i)
            m_threads.emplace_back(&ChunkGenerator::workerLoop, this);
    } catch (...) {
        shutdown();
        throw;
    }
}

ChunkGenerator::~ChunkGenerator()
{
    shutdown();
}

void ChunkGenerator::requestChunk(Chunk& c)
{
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_taskQueue.push({c.x,c.y,c.z,c.ticket});
    }
    m_condition.notify_one();
}

void ChunkGenerator::fetchReadyChunks(std::vector<ChunkResult> &outResults)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    while (!m_resultQueue.empty() && outResults.size() < 32) {
        outResults.push_back(std::move(m_resultQueue.front()));
        m_resultQueue.pop();
    }
}

void ChunkGenerator::requestLight(Chunk& c, const WorldLightingSettings& settings) {
    {
        std::lock_guard lock(m_mutex);
        lightTasks.push({{c.x,c.y,c.z,c.ticket},settings});
        ++pendingLights;
        c.queued = true;
    }
    m_condition.notify_one();
}

bool ChunkGenerator::pollLight(LightingJob& job) {
    std::lock_guard lock(m_mutex);
    if (lightResults.empty()) return false;
    job = std::move(lightResults.front());
    lightResults.pop();
    --pendingLights;
    return true;
}

void ChunkGenerator::shutdown()
{
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_running = false;
    }
    m_condition.notify_all();
    for (auto& worker : m_threads)
        if (worker.joinable()) worker.join();
}

void ChunkGenerator::workerLoop()
{
    bool preferLight = true;
    while(m_running)
    {
        ChunkTask task;
        {
            std::unique_lock<std::mutex> lock(m_mutex);
            m_condition.wait(lock, [this] {return !m_taskQueue.empty() || !lightTasks.empty() || !m_running;});
            if (!m_running) break;
            if (!lightTasks.empty() && (preferLight || m_taskQueue.empty())) {
                preferLight = false;
                auto job = std::move(lightTasks.front());
                lightTasks.pop();
                lock.unlock();
                auto& t = job.task;
                if (t.ticket.expired()) { --pendingLights; continue; }
                auto start = std::chrono::steady_clock::now();
                job.result = engine.solve(t.x,t.y,t.z,job.settings);
                job.elapsed = std::chrono::duration<double,std::milli>(
                    std::chrono::steady_clock::now()-start).count();
                lock.lock();
                lightResults.push(std::move(job));
                continue;
            }
            preferLight = true;
            task = m_taskQueue.front();
            m_taskQueue.pop();
        }

        if (task.ticket.expired()) continue;
        ChunkResult result;
        result.task = task;
        bool loaded = false;

        if (m_worldFiles) 
            loaded = m_worldFiles->getChunk(task.x, task.y, task.z, reinterpret_cast<char*>(result.blocks));
            
        if (!loaded)
        {
            // LOG_F(INFO, fmt::format("CHUNK_GEN: At {} {} {}", task.x, task.y, task.z).c_str());
            WorldGenerator::generate(result.blocks, task.x, task.y, task.z);
        } 
        // else LOG_F(INFO, fmt::format("CHUNK_GEN: Loaded {} {} {}", task.x, task.y, task.z).c_str());


        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_resultQueue.push(std::move(result));
        }
    }
}
