#pragma once
#include <array>
#include <raudio.h>
#include <vector>

namespace Mc {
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
        SoundManager();

        ~SoundManager();

        void play(SoundsEnum sound);

    private:
        std::array<std::vector<Sound>, static_cast<int>(SoundsEnum::COUNT)> sounds;
    };
}
