#pragma once
#include <array>
#include <raudio.h>
#include <unordered_map>
#include <vector>

#include "Common/Type.h"

namespace Mc {
    namespace Block {
        enum class Type : uint8_t;
    }

    enum class SoundsEnum {
        // Dig
        DigStone,
        DigGrass,
        DigWood,
        DigCloth,
        DigSand,
        // Step
        StepGrass,
        StepStone,
        StepSand,
        // random
        RandomGlass,
        RandomBreak,
        None,

        COUNT
    };

    class SoundManager {
    public:
        static void Play(const SoundsEnum sound) { Get().PlayImpl(sound); };

    private:
        static SoundManager &Get() {
            static SoundManager instance;
            return instance;
        }

        void PlayImpl(SoundsEnum sound) const;

        SoundManager();

        ~SoundManager();

        std::array<std::vector<Sound>, static_cast<int>(SoundsEnum::COUNT)> sounds;
    };

    inline const std::unordered_map<Block::Type, SoundsEnum> BlockBreakSound = {
        {Block::Type::GRASS, SoundsEnum::DigGrass},
        {Block::Type::DIRT, SoundsEnum::DigGrass},
        {Block::Type::STONE, SoundsEnum::DigStone},
        {Block::Type::SAND, SoundsEnum::DigSand},
        {Block::Type::DIAMOND_ORE, SoundsEnum::DigStone},
        {Block::Type::OAK_LOG, SoundsEnum::DigWood},
        {Block::Type::OAK_LEAVES, SoundsEnum::DigGrass},
        {Block::Type::GLASS, SoundsEnum::RandomGlass},
        {Block::Type::PINK_WOOL, SoundsEnum::DigCloth},
        {Block::Type::SNOW, SoundsEnum::DigCloth},
        {Block::Type::BEDROCK, SoundsEnum::DigStone},
        {Block::Type::WATER, SoundsEnum::None},
    };


    inline const std::unordered_map<Block::Type, SoundsEnum> BlockStepSound = {
        {Block::Type::GRASS, SoundsEnum::StepGrass},
        {Block::Type::DIRT, SoundsEnum::StepGrass},
        {Block::Type::STONE, SoundsEnum::StepStone},
        {Block::Type::SAND, SoundsEnum::StepSand},
        {Block::Type::DIAMOND_ORE, SoundsEnum::StepStone},
        {Block::Type::OAK_LOG, SoundsEnum::StepGrass}, // to fix
        {Block::Type::OAK_LEAVES, SoundsEnum::StepGrass}, // to fix
        {Block::Type::GLASS, SoundsEnum::RandomGlass},
        {Block::Type::PINK_WOOL, SoundsEnum::StepGrass}, // to fix
        {Block::Type::SNOW, SoundsEnum::StepSand}, // to fix
        {Block::Type::BEDROCK, SoundsEnum::StepStone},
        {Block::Type::WATER, SoundsEnum::None},
    };


    inline const std::unordered_map<Block::Type, SoundsEnum> BlockPlaceSound = {
        {Block::Type::GRASS, SoundsEnum::DigGrass},
        {Block::Type::DIRT, SoundsEnum::DigGrass},
        {Block::Type::STONE, SoundsEnum::DigStone},
        {Block::Type::SAND, SoundsEnum::DigSand},
        {Block::Type::DIAMOND_ORE, SoundsEnum::DigStone},
        {Block::Type::OAK_LOG, SoundsEnum::DigWood},
        {Block::Type::OAK_LEAVES, SoundsEnum::DigGrass}, // to fix
        {Block::Type::GLASS, SoundsEnum::DigStone},
        {Block::Type::PINK_WOOL, SoundsEnum::DigCloth},
        {Block::Type::SNOW, SoundsEnum::DigCloth}, // to fix
        {Block::Type::BEDROCK, SoundsEnum::DigStone},
        {Block::Type::WATER, SoundsEnum::None},
    };


}
