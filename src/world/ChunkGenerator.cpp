#include "ChunkGenerator.h"

#include <loguru.hpp>
#include "fmt/format.h"
#include "world/generation.h"

ChunkGenerator::ChunkGenerator(WorldFiles* worldFiles) : m_worldFiles(worldFiles)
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

void ChunkGenerator::requestChunk(int x, int y, int z)
{
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_taskQueue.push({x, y, z});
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
    while(m_running)
    {
        ChunkTask task;
        {
            std::unique_lock<std::mutex> lock(m_mutex);
            m_condition.wait(lock, [this] {return !m_taskQueue.empty() || !m_running;});
            if (!m_running) break;
            task = m_taskQueue.front();
            m_taskQueue.pop();
        }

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
