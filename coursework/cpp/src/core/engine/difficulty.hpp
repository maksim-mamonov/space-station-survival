#pragma once

#include "supplies.hpp"
#include <array>
#include <string>

namespace space_station
{

    // Уровень сложности — набор чисел, код правил от него не зависит
    struct Difficulty
    {
        std::string name{};
        Supplies startStock{};
        int badEventChance{ 0 };
        int goodEventChance{ 0 };
        int pirateStrength{ 0 };
        int rescueDay{ 0 };
        int rescueEnergy{ 0 };
    };

    [[nodiscard]] inline const std::array<Difficulty, 3>& AllDifficulties()
    {
        static const std::array<Difficulty, 3> all{ {
            { "лёгкая", { 36, 32, 12, 18, 3 }, 50, 25, 28, 10, 36 },
            { "обычная", { 28, 24, 9, 12, 2 }, 62, 18, 36, 12, 44 },
            { "тяжёлая", { 22, 18, 7, 8, 2 }, 66, 14, 40, 14, 48 },
        } };
        return all;
    }

} // namespace space_station
