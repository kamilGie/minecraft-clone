#pragma once
#include <array>
#include <bitset>
#include <unordered_map>
#include <unordered_set>

#include "SoundManager.h"
#include <utility>
#include <glm/vec3.hpp>
#include <glm/vec2.hpp>

namespace Mc::Block {
    enum class Type {
        AIR,
        GRASS,
        DIRT,
        STONE,
        SAND,
        DIAMOND_ORE,
        OAK_LOG,
        OAK_LEAVES,
        GLASS,
        PINK_WOOL,
        SNOW,
        BEDROCK,
        WATER,
        COUNT,
    };

    enum class FaceDirection {
        FRONT,
        BACK,
        LEFT,
        RIGHT,
        TOP,
        BOTTOM,
        COUNT
    };

    using FaceUVs = std::array<std::pair<int, int>, 6>;
    inline const std::unordered_map<Type, FaceUVs> BlockMeshFaces = {
        // --- BLOKI NATURALNE ---
        {Type::GRASS, {{{3, 15}, {3, 15}, {3, 15}, {3, 15}, {2, 15}, {18, 14}}}},
        {Type::DIRT, {{{18, 14}, {18, 14}, {18, 14}, {18, 14}, {18, 14}, {18, 14}}}},
        {Type::STONE, {{{19, 15}, {19, 15}, {19, 15}, {19, 15}, {19, 15}, {19, 15}}}},
        {Type::SAND, {{{5, 14}, {5, 14}, {5, 14}, {5, 14}, {5, 14}, {5, 14}}}},
        {Type::DIAMOND_ORE, {{{3, 11}, {3, 11}, {3, 11}, {3, 11}, {3, 11}, {3, 11}}}},
        {Type::OAK_LOG, {{{3, 12}, {3, 12}, {3, 12}, {3, 12}, {4, 12}, {4, 12}}}},
        {Type::OAK_LEAVES, {{{7, 10}, {7, 10}, {7, 10}, {7, 10}, {8, 10}, {8, 10}}}},
        {Type::GLASS, {{{24, 11}, {24, 11}, {24, 11}, {24, 11}, {24, 11}, {24, 11}}}},
        {Type::PINK_WOOL, {{{16, 5}, {16, 5}, {16, 5}, {16, 5}, {16, 5}, {16, 5}}}},
        {Type::SNOW, {{{1, 15}, {1, 15}, {1, 15}, {1, 15}, {12, 10}, {18, 14}}}},
        {Type::BEDROCK, {{{0, 14}, {0, 14}, {0, 14}, {0, 14}, {0, 14}, {0, 14}}}},// to fix
        {Type::WATER, {{{13, 4}, {13, 4}, {13, 4}, {13, 4}, {13, 4}, {13, 4}}}},// to fix

    };

    inline const std::unordered_map<Type, SoundsEnum> BlockBreakSound = {
        {Type::GRASS, SoundsEnum::DigGrass},
        {Type::DIRT, SoundsEnum::DigGrass},
        {Type::STONE, SoundsEnum::DigStone},
        {Type::SAND, SoundsEnum::DigSand},
        {Type::DIAMOND_ORE, SoundsEnum::DigStone},
        {Type::OAK_LOG, SoundsEnum::DigWood},
        {Type::OAK_LEAVES, SoundsEnum::DigGrass},
        {Type::GLASS, SoundsEnum::RandomGlass},
        {Type::PINK_WOOL, SoundsEnum::DigCloth},
        {Type::SNOW, SoundsEnum::DigCloth},
        {Type::BEDROCK, SoundsEnum::DigStone},
        {Type::WATER, SoundsEnum::None},
    };

    inline const std::unordered_map<Type, SoundsEnum> BlockPlaceSound = {
        {Type::GRASS, SoundsEnum::DigGrass},
        {Type::DIRT, SoundsEnum::DigGrass},
        {Type::STONE, SoundsEnum::DigStone},
        {Type::SAND, SoundsEnum::DigSand},
        {Type::DIAMOND_ORE, SoundsEnum::DigStone},
        {Type::OAK_LOG, SoundsEnum::DigWood},
        {Type::OAK_LEAVES, SoundsEnum::DigGrass}, // to fix
        {Type::GLASS, SoundsEnum::DigStone},
        {Type::PINK_WOOL, SoundsEnum::DigCloth},
        {Type::SNOW, SoundsEnum::DigCloth}, // to fix
        {Type::BEDROCK, SoundsEnum::DigStone},
        {Type::WATER, SoundsEnum::None},
    };


    inline const std::unordered_map<Type, SoundsEnum> BlockStepSound = {
        {Type::GRASS, SoundsEnum::StepGrass},
        {Type::DIRT, SoundsEnum::StepGrass},
        {Type::STONE, SoundsEnum::StepStone},
        {Type::SAND, SoundsEnum::StepSand},
        {Type::DIAMOND_ORE, SoundsEnum::StepStone},
        {Type::OAK_LOG, SoundsEnum::StepGrass}, // to fix
        {Type::OAK_LEAVES, SoundsEnum::StepGrass}, // to fix
        {Type::GLASS, SoundsEnum::RandomGlass},
        {Type::PINK_WOOL, SoundsEnum::StepGrass}, // to fix
        {Type::SNOW, SoundsEnum::StepSand}, // to fix
        {Type::BEDROCK, SoundsEnum::StepStone},
        {Type::WATER, SoundsEnum::None},
    };

    inline const std::unordered_set TransparentBlocks = {
        Type::AIR,
        Type::GLASS,
        Type::OAK_LEAVES,
        Type::WATER
    };


    struct Face {
        struct Vertex {
            glm::vec3 position;
            glm::vec2 uv;
        };

        std::array<Vertex, 4> vertices;
        FaceDirection faceDirection;
        static constexpr std::array<unsigned int, 6> indices = {0, 2, 1, 0, 3, 2};

        Face(glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d,
             FaceDirection faceDirection) : faceDirection(faceDirection),
                                            vertices({
                                                Vertex{a, {1, 1}},
                                                {b, {0, 1}},
                                                {c, {0, 0}},
                                                {d, {1, 0}}
                                            }) {
        }
    };

    inline const std::array<Face, 6> BlockFaces{
        Face({1, 1, 0}, {0, 1, 0}, {0, 0, 0}, {1, 0, 0}, FaceDirection::FRONT),
        Face({0, 1, 1}, {1, 1, 1}, {1, 0, 1}, {0, 0, 1}, FaceDirection::BACK),
        Face({0, 1, 0}, {0, 1, 1}, {0, 0, 1}, {0, 0, 0}, FaceDirection::LEFT),
        Face({1, 1, 1}, {1, 1, 0}, {1, 0, 0}, {1, 0, 1}, FaceDirection::RIGHT),
        Face({1, 1, 1}, {0, 1, 1}, {0, 1, 0}, {1, 1, 0}, FaceDirection::TOP),
        Face({1, 0, 0}, {0, 0, 0}, {0, 0, 1}, {1, 0, 1}, FaceDirection::BOTTOM)
    };
}
