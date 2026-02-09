#pragma once
#include <array>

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

    enum class FaceDirection :uint8_t {
        FRONT,
        BACK,
        LEFT,
        RIGHT,
        TOP,
        BOTTOM,
    };

    using UV = std::pair<uint8_t, uint8_t>;
    using FaceUVs = std::array<UV, 6>;
    constexpr size_t BLOCK_COUNT = (magic_enum::enum_count<Type>());

    constexpr std::array<FaceUVs, BLOCK_COUNT> BlockMeshFaces = [] {
        std::array<FaceUVs, BLOCK_COUNT> faceUVs{};

        struct Setter {
            std::array<FaceUVs, BLOCK_COUNT> &target;

            constexpr void operator()(const Type type, UV all) const {
                target[std::to_underlying(type)] = {all, all, all, all, all, all};
            }

            constexpr void operator()(const Type type, const UV top, const UV bottom, const UV sides) const {
                target[std::to_underlying(type)] = {sides, sides, sides, sides, top, bottom};
            }
        };

        Setter Set{faceUVs};

        Set(Type::GRASS, {2, 15}, {18, 14}, {3, 15});
        Set(Type::SNOW, {12, 10}, {18, 14}, {1, 15});
        Set(Type::OAK_LOG, {4, 12}, {4, 12}, {3, 12});
        Set(Type::OAK_LEAVES, {8, 10}, {8, 10}, {7, 10});

        Set(Type::DIRT, {18, 14});
        Set(Type::STONE, {19, 15});
        Set(Type::SAND, {5, 14});
        Set(Type::DIAMOND_ORE, {3, 11});
        Set(Type::GLASS, {24, 11});
        Set(Type::PINK_WOOL, {16, 5});
        Set(Type::BEDROCK, {0, 14});
        Set(Type::WATER, {13, 4});

        return faceUVs;
    }();

    inline FaceUVs GetBlockMeshFaces(const Type type) {
        return BlockMeshFaces[std::to_underlying(type)];
    }

    inline UV GetBlockMeshFace(const Type type, const FaceDirection faceDirection) {
        return GetBlockMeshFaces(type)[std::to_underlying(faceDirection)];
    }

    namespace BlockFlags {
        constexpr uint8_t NONE = 0;
        constexpr uint8_t MESH_TRANSPARENT = 1 << 0;
    }

    constexpr std::array<uint8_t, BLOCK_COUNT> Properties = [] {
        std::array<uint8_t, BLOCK_COUNT> props{};

        auto Set = [&](const Type type, auto... flags) {
            props[std::to_underlying(type)] = (flags | ... | 0);
        };

        Set(Type::AIR, BlockFlags::MESH_TRANSPARENT);
        Set(Type::WATER, BlockFlags::MESH_TRANSPARENT);
        Set(Type::GLASS, BlockFlags::MESH_TRANSPARENT);
        Set(Type::OAK_LEAVES, BlockFlags::MESH_TRANSPARENT);

        return props;
    }();

    inline bool IsTransparent(const Type type) {
        return Properties[std::to_underlying(type)] & BlockFlags::MESH_TRANSPARENT;
    }

    // constexpr std::array<uint8_t, BLOCK_COUNT> LightDamping = [] {
    //     std::array<uint8_t, BLOCK_COUNT> damping{};
    //     damping.fill(15);
    //
    //     auto Set = [&](Type type, uint8_t val) {
    //         damping[std::to_underlying(type)] = val;
    //     };
    //
    //     Set(Type::AIR,   1);
    //     Set(Type::GLASS, 1);
    //     Set(Type::WATER, 3);
    //     Set(Type::OAK_LEAVES, 3);
    //
    //     return damping;
    // }();

    // inline uint8_t GetLightDamping(Type type) {
    //     return LightDamping[std::to_underlying(type)];
    // }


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
