#pragma once

#include <cstdint>
#include <ranges>

namespace space_station
{

    // Источник случайности. В проверках подменяется заранее заданным.
    class IRandomSource
    {
    public:
        virtual ~IRandomSource() = default;

        // Целое число от min до max включительно
        [[nodiscard]] virtual int Next(int min, int max) = 0;

        // true с вероятностью percent процентов
        [[nodiscard]] bool Chance(int percent)
        {
            return Next(1, 100) <= percent;
        }

        // Случайный элемент любого контейнера с доступом по номеру
        template <std::ranges::random_access_range Items>
        [[nodiscard]] std::ranges::range_value_t<Items> Pick(const Items& items)
        {
            const int last = static_cast<int>(std::ranges::ssize(items)) - 1;
            return *(std::ranges::begin(items) + Next(0, last));
        }
    };

    // Генератор SplitMix64. Его состояние — одно число, поэтому загруженная партия
    // продолжается так же, как шла бы без сохранения.
    class GameRandom final : public IRandomSource
    {
    private:
        std::uint64_t m_state{ 0 };

    public:
        explicit GameRandom(std::uint64_t state)
            : m_state{ state }
        {
        }

        [[nodiscard]] std::uint64_t GetState() const
        {
            return m_state;
        }

        [[nodiscard]] int Next(int min, int max) override;
    };

} // namespace space_station
