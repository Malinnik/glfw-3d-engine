#include "block.h"
#include <vector>
#include "loguru.hpp"
#include "fmt/format.h"


namespace blocks
{   
    std::map<unsigned int, std::string> REGISTRY = {};
    std::map<std::string, unsigned int> NAME_TO_ID = {};
    std::map<std::string, Block*> NAME_TO_BLOCK = {};

    // Block::Block() {}

    Block::Block(unsigned int id, BlockTextures textures) : id(id), textures(textures) {}

    unsigned int add(std::string uniqueBlockName)
    {
        unsigned int size = blocks::REGISTRY.size();
        
        for (auto const& [key, value] : blocks::REGISTRY)
        {
            if (value == uniqueBlockName)
            {
                LOG_F(WARNING, fmt::format("Name for {} already exists", uniqueBlockName).c_str());
                return key;
            }
        }
        
        LOG_F(INFO, fmt::format("BLOCK::REGISTERED: {}: {}", size, uniqueBlockName).c_str());
        
        blocks::REGISTRY.insert({size, uniqueBlockName});
        return size;
    }

    static std::vector<Block*> byId;

    Block* get(unsigned int id)
    {
        return id < byId.size() ? byId[id] : nullptr;
    }

    Block* registerBlock(Block* block)
    {
        std::string blockName = REGISTRY[block->id];
        
        if (byId.size() <= block->id) byId.resize(block->id + 1);
        byId[block->id] = block;
        NAME_TO_ID.insert({blockName, block->id});
        NAME_TO_BLOCK.insert({blockName, block});
        
        return block;
    }

    
}