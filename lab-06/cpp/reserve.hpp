#pragma once

#include <concepts>
#include <stdexcept>

namespace space_station
{

    // Концепт: тип — число (целое или с плавающей точкой), но не bool
    template <typename T>
    concept Numeric = (std::integral<T> || std::floating_point<T>) && !std::same_as<T, bool>;

    // На сколько полных суток хватит запаса при заданном суточном расходе.
    // Формула одна, а типы разные: провизия считается в целых единицах (int),
    // кислород — в процентах баллона (double). Шаблон целиком в заголовке.
    template <Numeric T>
    [[nodiscard]] int DaysLeft(T stock, T dailyUsage)
    {
        if (dailyUsage <= 0)
        {
            throw std::invalid_argument{ "DaysLeft: суточный расход должен быть положительным" };
        }
        if (stock <= 0)
        {
            return 0;
        }
        return static_cast<int>(stock / dailyUsage);
    }

} // namespace space_station
