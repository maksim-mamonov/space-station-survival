#include "game_random.hpp"
#include <stdexcept>

namespace space_station
{

    int GameRandom::Next(int min, int max)
    {
        if (max < min)
        {
            throw std::invalid_argument{ "GameRandom: максимум меньше минимума" };
        }

        m_state += 0x9E3779B97F4A7C15ULL;
        std::uint64_t mixed = m_state;
        mixed = (mixed ^ (mixed >> 30)) * 0xBF58476D1CE4E5B9ULL;
        mixed = (mixed ^ (mixed >> 27)) * 0x94D049BB133111EBULL;
        mixed ^= mixed >> 31;

        const auto range = static_cast<std::uint64_t>(max - min) + 1;
        return min + static_cast<int>(mixed % range);
    }

} // namespace space_station
