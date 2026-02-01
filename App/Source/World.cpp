#include <imgui.h>
#include "World.h"
#include "Utils/directionVector.h"
#include "Utils/PositionTo.h"
#include "Core/Utils/arrayGet.h"
#include <glm/common.hpp>
#include <boost/asio/post.hpp>
#include <algorithm>
#define GLM_ENABLE_EXPERIMENTAL
#include "SetChunkMesh.h"
#include "Core/Log/Log.h"

namespace {
    constexpr int CHUNK_AREA = Mc::CHUNK_WIDTH * Mc::CHUNK_WIDTH;

    int fast_mod(const int x) {
        return x & (Mc::CHUNK_WIDTH - 1);
    }
}

namespace Mc {
    void ChunkData::SetBlockType(int x, int y, int z, const Block::Type newType) {
        assert(x >= 0 && x < CHUNK_WIDTH);
        assert(y >= 0 && y < CHUNK_HEIGHT);
        assert(z >= 0 && z < CHUNK_WIDTH);
        blocks[x + z * CHUNK_WIDTH + y * CHUNK_AREA] = newType;
    }

    Block::Type ChunkData::GetBlockType(int x, int y, int z) const {
        if (y < 0 || y >= CHUNK_HEIGHT) { return Block::Type::AIR; }
        assert(x >= 0 && x < CHUNK_WIDTH);
        assert(z >= 0 && z < CHUNK_WIDTH);
        return blocks[x + z * CHUNK_WIDTH + y * CHUNK_AREA];
    }

    void ChunkData::SetLight(int x, int y, int z, uint8_t newLight) {
        assert(x >= 0 && x < CHUNK_WIDTH);
        assert(y >= 0 && y < CHUNK_HEIGHT);
        assert(z >= 0 && z < CHUNK_WIDTH);
        light[x + z * CHUNK_WIDTH + y * CHUNK_AREA] = newLight;
    }

    uint8_t ChunkData::GetLight(int x, int y, int z) const {
        if (y < 0 || y >= CHUNK_HEIGHT) { return 15; }
        assert(x >= 0 && x < CHUNK_WIDTH);
        assert(z >= 0 && z < CHUNK_WIDTH);
        return light[x + z * CHUNK_WIDTH + y * CHUNK_AREA];
    }

    Block::Type World::GetBlockAt(glm::vec3 position) const {
        ChunkPos chunkPos = PositionToChunkPos(position);

        int x = fast_mod(static_cast<int>(std::floor(position.x)));
        int z = fast_mod(static_cast<int>(std::floor(position.z)));
        int y = static_cast<int>(position.y);

        if (auto it = m_chunkData.find(chunkPos); it != m_chunkData.end()) {
            return it->second->GetBlockType(x, y, z);
        }
        return Block::Type::AIR;
    }

    void World::SetBlockType(const glm::vec3 position, const Block::Type newType) {
        ChunkPos chunkPos = PositionToChunkPos(position);
        int x = fast_mod(static_cast<int>(std::floor(position.x)));
        int z = fast_mod(static_cast<int>(std::floor(position.z)));
        int y = static_cast<int>(position.y);

        auto it = m_chunkData.find(chunkPos);
        if (it != m_chunkData.end()) {
            it->second->SetBlockType(x, y, z, newType);
        }

        m_dirtyChunks.insert({{chunkPos},std::nullopt,true});
    }


    std::vector<std::unique_ptr<ChunkMeshResult> > World::SyncAndGetReadyMeshes() {
        auto result = m_meshResults.PopAll();
        for (auto &res: result) {
            if (auto it = m_chunkData.find(res->pos); it != m_chunkData.end()) {
                assert(std::ranges::any_of(res->updatedLight,[](auto l){return l >0;}));
                it->second->light = std::move(res->updatedLight);
            }
            if (res->updatedLightChunks[0])
                m_dirtyChunks.insert(DirtyChunk{{res->pos.x - 1, res->pos.z}, {ChunkNeighbour::LEFT}});

            if (res->updatedLightChunks[1])
                m_dirtyChunks.insert(DirtyChunk{{res->pos.x + 1, res->pos.z}, {ChunkNeighbour::RIGHT}});

            if (res->updatedLightChunks[2])
                m_dirtyChunks.insert(DirtyChunk{{res->pos.x, res->pos.z - 1}, {ChunkNeighbour::FRONT}});

            if (res->updatedLightChunks[3])
                m_dirtyChunks.insert(DirtyChunk{{res->pos.x, res->pos.z + 1}, {ChunkNeighbour::BACK}});
        }
        return result;
    }

    void World::BreakBlock(const glm::vec3 &pos, float m_damaging_time) {
        Block::Type blockType = GetBlockAt(pos);
        if (m_damaging_time < 0.3) {
            return;
        }

        SetBlockType(pos, Block::Type::AIR);
        assert(Block::BlockBreakSound.contains(blockType));
        SoundManager::Play(Block::BlockBreakSound.at(blockType));
        LOG_TRACE("break {0} at {1}", blockType, pos);
    }

    void World::PlaceBlock(const glm::vec3 &pos, Block::Type blockType) {
        if (pos.y > CHUNK_HEIGHT - 1) {
            LOG_WARN("reach height limit");
            return;
        }
        if (pos.y < 0) {
            LOG_WARN("reach min height limit");
            return;
        }
        if (GetBlockAt(pos) != Block::Type::AIR) {
            LOG_WARN("bad placing block math");
        }
        SetBlockType(pos, blockType);
        SoundManager::Play(Block::BlockPlaceSound.at(blockType));
        LOG_TRACE("place {0} at {1}", blockType, pos);
    }

    void World::Update(float deltaTime, glm::vec3 position) {
        for (auto &genChunk: m_generatedChunks.PopAll()) {
            const auto pos = genChunk->pos;
            m_dirtyChunks.insert({pos});
            m_dirtyChunks.insert({pos.x + 1, pos.z});
            m_dirtyChunks.insert({pos.x - 1, pos.z});
            m_dirtyChunks.insert({pos.x, pos.z + 1});
            m_dirtyChunks.insert({pos.x, pos.z - 1});
            m_chunkData[pos] = std::move(genChunk);
        }


        for (const auto &dirty_chunk: m_dirtyChunks) {
            ChunkPos cPos = {dirty_chunk.pos.x, dirty_chunk.pos.z};
            ChunkPos lPos = {dirty_chunk.pos.x - 1, dirty_chunk.pos.z};
            ChunkPos rPos = {dirty_chunk.pos.x + 1, dirty_chunk.pos.z};
            ChunkPos fPos = {dirty_chunk.pos.x, dirty_chunk.pos.z - 1};
            ChunkPos bPos = {dirty_chunk.pos.x, dirty_chunk.pos.z + 1};
            if (
                m_chunkData.contains(cPos) &&
                m_chunkData.contains(lPos) &&
                m_chunkData.contains(rPos) &&
                m_chunkData.contains(fPos) &&
                m_chunkData.contains(bPos)
            ) {
                auto snapshot = std::make_shared<ChunkSnapshot>();
                snapshot->center = *m_chunkData.at(cPos);
                snapshot->left = *m_chunkData.at(lPos);
                snapshot->right = *m_chunkData.at(rPos);
                snapshot->front = *m_chunkData.at(fPos);
                snapshot->back = *m_chunkData.at(bPos);

                boost::asio::post(dirty_chunk.priority ? m_urgentPool : m_backgroundPool, [this, snapshot,dirty_chunk] {
                    auto start = std::chrono::high_resolution_clock::now();
                    std::bitset<4> updatedLightChunks = ComputeLight(snapshot,dirty_chunk.trigeringChunk);
                    auto end = std::chrono::high_resolution_clock::now();
                    std::chrono::duration<double> elapsed_seconds = end - start;
                    LOG_TRACE("ComputeLight took: {0} ms", elapsed_seconds.count());
                    auto res = std::make_unique<ChunkMeshResult>(SetChunkMesh(*snapshot));
                    res->updatedLightChunks = updatedLightChunks;
                    m_meshResults.Push(std::move(res));
                });
            }
        }
        m_dirtyChunks.clear();

        auto centerChunkPos = PositionToChunkPos(position);
        if (centerChunkPos == lastChunkPos) return;
        lastChunkPos = centerChunkPos;

        m_chunksToDraw.clear();
        for (const auto &[x, z]: m_chunkOffsetIt) {
            const ChunkPos chunkPos{x + centerChunkPos.x, z + centerChunkPos.z};
            if (!m_chunkGenerated.contains(chunkPos)) {
                m_chunkGenerated.emplace(chunkPos);
                boost::asio::post(m_backgroundPool, [this , chunkPos] {
                    auto chunkData = std::make_unique<ChunkData>();
                    chunkData->pos = chunkPos;
                    m_terrainGenerator.FillChunk(*chunkData);
                    m_generatedChunks.Push(std::move(chunkData));
                });
            }
            m_chunksToDraw.push_back(chunkPos);
        }
    }

    void World::OnImGuiRender() {
        if (ImGui::SliderInt("render distance", &m_renderDistance, 1, 32)) {
            m_chunkOffsetIt.updateRenderDistance(m_renderDistance);
        }
    }
}
