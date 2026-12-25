#pragma once

#include <ostream>

namespace space_station
{

    // Припасы станции: кислород, провизия, детали, энергия — значимый класс.
    // Складываются (добыча экспедиции), вычитаются (расход) и умножаются на число
    // (паёк на одного × численность экипажа), как обычные числа.
    class Supplies
    {
    private:
        int m_oxygen{ 0 };
        int m_food{ 0 };
        int m_parts{ 0 };
        int m_energy{ 0 };

    public:
        Supplies() = default;

        // explicit: число не превратится в припасы незаметно (Supplies s = 5; не скомпилируется)
        explicit Supplies(int oxygen, int food = 0, int parts = 0, int energy = 0);

        // Составные операторы — методы: меняют сам объект и возвращают ссылку на него
        Supplies& operator+=(const Supplies& other);
        Supplies& operator-=(const Supplies& other);
        Supplies& operator*=(int count);

        // Бинарные операторы — свободные функции-друзья, выражены через составные.
        // Оба операнда равноправны, поэтому работает и daily * 4, и 4 * daily.
        friend Supplies operator+(Supplies left, const Supplies& right)
        {
            left += right;
            return left;
        }

        friend Supplies operator-(Supplies left, const Supplies& right)
        {
            left -= right;
            return left;
        }

        friend Supplies operator*(Supplies supplies, int count)
        {
            supplies *= count;
            return supplies;
        }

        friend Supplies operator*(int count, const Supplies& supplies)
        {
            return supplies * count;
        }

        // Равенство всех четырёх полей; != компилятор выведет сам (C++20)
        bool operator==(const Supplies& other) const = default;

        [[nodiscard]] int GetFood() const
        {
            return m_food;
        }

        [[nodiscard]] int GetParts() const
        {
            return m_parts;
        }

        // Хватает ли запасов на need: каждого ресурса не меньше, чем нужно
        [[nodiscard]] bool Covers(const Supplies& need) const;

        // Вывод в поток — свободная функция (левый операнд — поток), но ей нужны
        // закрытые поля, поэтому класс сам объявляет её другом
        friend std::ostream& operator<<(std::ostream& out, const Supplies& supplies);
    };

} // namespace space_station
