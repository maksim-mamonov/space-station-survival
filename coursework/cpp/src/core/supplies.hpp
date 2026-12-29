#pragma once

#include <array>
#include <string>
#include <string_view>

namespace space_station
{

    // Припасы: кислород, провизия, детали, энергия и медикаменты — значимый тип.
    // Складываются (добыча), вычитаются (расход) и умножаются на число (паёк × экипаж).
    // Агрегат, поэтому пишется Supplies{ .food = 6 }: видно, о каком ресурсе речь.
    struct Supplies
    {
        int oxygen{ 0 };
        int food{ 0 };
        int parts{ 0 };
        int energy{ 0 };
        int medicine{ 0 };

        // Отрицательных запасов не бывает: -= бросает NotEnoughResource, запас при этом не меняется
        Supplies& operator+=(const Supplies& other);
        Supplies& operator-=(const Supplies& other);
        Supplies& operator*=(int count);

        friend Supplies operator+(Supplies left, const Supplies& right)
        {
            return left += right;
        }

        friend Supplies operator-(Supplies left, const Supplies& right)
        {
            return left -= right;
        }

        friend Supplies operator*(Supplies supplies, int count)
        {
            return supplies *= count;
        }

        bool operator==(const Supplies& other) const = default;

        [[nodiscard]] bool IsEmpty() const
        {
            return *this == Supplies{};
        }

        // Каждого ресурса не меньше, чем нужно
        [[nodiscard]] bool Covers(const Supplies& need) const;

        // Бросает NotEnoughResource с названием первого недостающего ресурса
        void EnsureCovers(const Supplies& need) const;

        // Меньшее по каждому ресурсу: сколько есть, но не больше требуемого
        [[nodiscard]] Supplies LimitedTo(const Supplies& limit) const;

        [[nodiscard]] int Total() const;

        // «кислород 3, провизия 7»; пустые ресурсы пропускаются
        [[nodiscard]] std::string ToString() const;
    };

    // Название ресурса и указатель на поле: операции выше обходят ресурсы одним циклом,
    // а новый ресурс достаточно добавить сюда
    struct ResourceField
    {
        std::string_view name{};
        int Supplies::*value{};
    };

    inline constexpr std::array<ResourceField, 5> RESOURCES{ {
        { "кислород", &Supplies::oxygen },
        { "провизия", &Supplies::food },
        { "детали", &Supplies::parts },
        { "энергия", &Supplies::energy },
        { "медикаменты", &Supplies::medicine },
    } };

} // namespace space_station
