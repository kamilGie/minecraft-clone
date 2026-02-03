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
}
