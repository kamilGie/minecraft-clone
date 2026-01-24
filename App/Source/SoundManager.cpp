#include "SoundManager.h"

#include <cassert>
#include <iostream>
#include <string>


Mc::SoundManager::SoundManager() {
    const std::string digPath = RESOURCES_PATH "minecraft/assets/sound/dig/";

    sounds[static_cast<int>(SoundsEnum::DigStone)].emplace_back(LoadSound((digPath + "stone1.ogg").c_str()));
    sounds[static_cast<int>(SoundsEnum::DigStone)].emplace_back(LoadSound((digPath + "stone2.ogg").c_str()));
    sounds[static_cast<int>(SoundsEnum::DigStone)].emplace_back(LoadSound((digPath + "stone3.ogg").c_str()));
    sounds[static_cast<int>(SoundsEnum::DigStone)].emplace_back(LoadSound((digPath + "stone4.ogg").c_str()));

    sounds[static_cast<int>(SoundsEnum::DigWood)].emplace_back(LoadSound((digPath + "wood1.ogg").c_str()));
    sounds[static_cast<int>(SoundsEnum::DigWood)].emplace_back(LoadSound((digPath + "wood2.ogg").c_str()));
    sounds[static_cast<int>(SoundsEnum::DigWood)].emplace_back(LoadSound((digPath + "wood3.ogg").c_str()));
    sounds[static_cast<int>(SoundsEnum::DigWood)].emplace_back(LoadSound((digPath + "wood4.ogg").c_str()));

    sounds[static_cast<int>(SoundsEnum::DigCloth)].emplace_back(LoadSound((digPath + "cloth1.ogg").c_str()));
    sounds[static_cast<int>(SoundsEnum::DigCloth)].emplace_back(LoadSound((digPath + "cloth2.ogg").c_str()));
    sounds[static_cast<int>(SoundsEnum::DigCloth)].emplace_back(LoadSound((digPath + "cloth3.ogg").c_str()));
    sounds[static_cast<int>(SoundsEnum::DigCloth)].emplace_back(LoadSound((digPath + "cloth4.ogg").c_str()));

    sounds[static_cast<int>(SoundsEnum::DigGrass)].emplace_back(LoadSound((digPath + "grass1.ogg").c_str()));
    sounds[static_cast<int>(SoundsEnum::DigGrass)].emplace_back(LoadSound((digPath + "grass2.ogg").c_str()));
    sounds[static_cast<int>(SoundsEnum::DigGrass)].emplace_back(LoadSound((digPath + "grass3.ogg").c_str()));
    sounds[static_cast<int>(SoundsEnum::DigGrass)].emplace_back(LoadSound((digPath + "grass4.ogg").c_str()));

    sounds[static_cast<int>(SoundsEnum::DigSand)].emplace_back(LoadSound((digPath + "sand1.ogg").c_str()));
    sounds[static_cast<int>(SoundsEnum::DigSand)].emplace_back(LoadSound((digPath + "sand2.ogg").c_str()));
    sounds[static_cast<int>(SoundsEnum::DigSand)].emplace_back(LoadSound((digPath + "sand3.ogg").c_str()));
    sounds[static_cast<int>(SoundsEnum::DigSand)].emplace_back(LoadSound((digPath + "sand4.ogg").c_str()));


    const std::string stepPath = RESOURCES_PATH "minecraft/assets/sound/step/";

    sounds[static_cast<int>(SoundsEnum::StepGrass)].emplace_back(LoadSound((stepPath + "grass1.ogg").c_str()));
    sounds[static_cast<int>(SoundsEnum::StepGrass)].emplace_back(LoadSound((stepPath + "grass2.ogg").c_str()));
    sounds[static_cast<int>(SoundsEnum::StepGrass)].emplace_back(LoadSound((stepPath + "grass3.ogg").c_str()));
    sounds[static_cast<int>(SoundsEnum::StepGrass)].emplace_back(LoadSound((stepPath + "grass4.ogg").c_str()));
    sounds[static_cast<int>(SoundsEnum::StepGrass)].emplace_back(LoadSound((stepPath + "grass5.ogg").c_str()));
    sounds[static_cast<int>(SoundsEnum::StepGrass)].emplace_back(LoadSound((stepPath + "grass6.ogg").c_str()));

    sounds[static_cast<int>(SoundsEnum::StepStone)].emplace_back(LoadSound((stepPath + "stone1.ogg").c_str()));
    sounds[static_cast<int>(SoundsEnum::StepStone)].emplace_back(LoadSound((stepPath + "stone2.ogg").c_str()));
    sounds[static_cast<int>(SoundsEnum::StepStone)].emplace_back(LoadSound((stepPath + "stone3.ogg").c_str()));
    sounds[static_cast<int>(SoundsEnum::StepStone)].emplace_back(LoadSound((stepPath + "stone4.ogg").c_str()));
    sounds[static_cast<int>(SoundsEnum::StepStone)].emplace_back(LoadSound((stepPath + "stone5.ogg").c_str()));
    sounds[static_cast<int>(SoundsEnum::StepStone)].emplace_back(LoadSound((stepPath + "stone6.ogg").c_str()));

    sounds[static_cast<int>(SoundsEnum::StepSand)].emplace_back(LoadSound((stepPath + "sand1.ogg").c_str()));
    sounds[static_cast<int>(SoundsEnum::StepSand)].emplace_back(LoadSound((stepPath + "sand2.ogg").c_str()));
    sounds[static_cast<int>(SoundsEnum::StepSand)].emplace_back(LoadSound((stepPath + "sand3.ogg").c_str()));
    sounds[static_cast<int>(SoundsEnum::StepSand)].emplace_back(LoadSound((stepPath + "sand4.ogg").c_str()));
    sounds[static_cast<int>(SoundsEnum::StepSand)].emplace_back(LoadSound((stepPath + "sand5.ogg").c_str()));

    const std::string randomPath = RESOURCES_PATH "minecraft/assets/sound/random/";
    sounds[static_cast<int>(SoundsEnum::RandomGlass)].emplace_back(LoadSound((randomPath + "glass1.ogg").c_str()));
    sounds[static_cast<int>(SoundsEnum::RandomGlass)].emplace_back(LoadSound((randomPath + "glass2.ogg").c_str()));
    sounds[static_cast<int>(SoundsEnum::RandomGlass)].emplace_back(LoadSound((randomPath + "glass3.ogg").c_str()));

    sounds[static_cast<int>(SoundsEnum::RandomBreak)].emplace_back(LoadSound((randomPath + "break.ogg").c_str()));

    for (auto soundVec: sounds) {
        for (auto sound: soundVec) {
            assert(sound.stream.buffer!=nullptr);
        }
    }
}

Mc::SoundManager::~SoundManager() {
    for (auto &soundVec: sounds) {
        for (auto sound: soundVec) {
            UnloadSound(sound);
        }
    }
    CloseAudioDevice();
}

void Mc::SoundManager::PlayImpl(SoundsEnum sound) const {
    if (sound == SoundsEnum::None) return;

    const float pitch = 0.8f + (static_cast<float>(rand()) / (RAND_MAX / (1.2f - 0.8f)));
    const auto s = sounds[static_cast<int>(sound)][rand() % sounds[static_cast<int>(sound)].size()];
    SetSoundPitch(s, pitch);
    PlaySound(s);
}