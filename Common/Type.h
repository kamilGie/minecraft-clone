#pragma once
#include <array>
#include <unordered_map>
#include <unordered_set>

#include <utility>
#include <glm/vec3.hpp>
#include <glm/vec2.hpp>

#include "magic_enum.h"

namespace Mc::Block {
    enum class Type: uint8_t {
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
    };

    enum class FaceDirection {
        FRONT,
        BACK,
        LEFT,
        RIGHT,
        TOP,
        BOTTOM,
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
        {Type::BEDROCK, {{{0, 14}, {0, 14}, {0, 14}, {0, 14}, {0, 14}, {0, 14}}}}, // to fix
        {Type::WATER, {{{13, 4}, {13, 4}, {13, 4}, {13, 4}, {13, 4}, {13, 4}}}}, // to fix

    };

    struct BlockProperties {
        bool transparent = false;
        bool solid = true;
        bool blockLight = true;
    };

    constexpr size_t BLOCK_COUNT = (magic_enum::enum_count<Type>());
    constexpr std::array<BlockProperties, BLOCK_COUNT> Properties = []() {
        std::array<BlockProperties, BLOCK_COUNT> props{};

        auto Set = [&](Type type, bool transparent=false, bool solid=true, bool blockLight=true) {
            props[static_cast<size_t>(type)] = {transparent, solid,blockLight};
        };

        Set(Type::AIR, true, false,false);
        Set(Type::WATER, true, false);
        Set(Type::GLASS, true, true,false);
        Set(Type::OAK_LEAVES, true, true);

        return props;
    }();

    inline bool IsTransparent(const Type type) {
        return Properties[std::to_underlying(type)].transparent;
    }

    inline bool IsSolid(const Type type) {
        return Properties[std::to_underlying(type)].solid;
    }

    inline bool IsBlockingLight(const Type type) {
        return Properties[std::to_underlying(type)].blockLight;
    }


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
