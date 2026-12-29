#include "supplies.hpp"
#include <stdexcept>

namespace space_station
{

    Supplies::Supplies(int oxygen, int food, int parts, int energy)
        : m_oxygen{ oxygen }
        , m_food{ food }
        , m_parts{ parts }
        , m_energy{ energy }
    {
        if (oxygen < 0 || food < 0 || parts < 0 || energy < 0)
        {
            throw std::invalid_argument{ "Supplies: количество не может быть отрицательным" };
        }
    }

    Supplies& Supplies::operator+=(const Supplies& other)
    {
        m_oxygen += other.m_oxygen;
        m_food += other.m_food;
        m_parts += other.m_parts;
        m_energy += other.m_energy;
        return *this;
    }

    Supplies& Supplies::operator-=(const Supplies& other)
    {
        // Отрицательных запасов не бывает: перед вычитанием проверяют Covers()
        if (!Covers(other))
        {
            throw std::invalid_argument{ "Supplies: вычитается больше, чем есть" };
        }
        m_oxygen -= other.m_oxygen;
        m_food -= other.m_food;
        m_parts -= other.m_parts;
        m_energy -= other.m_energy;
        return *this;
    }

    Supplies& Supplies::operator*=(int count)
    {
        if (count < 0)
        {
            throw std::invalid_argument{ "Supplies: множитель не может быть отрицательным" };
        }
        m_oxygen *= count;
        m_food *= count;
        m_parts *= count;
        m_energy *= count;
        return *this;
    }

    bool Supplies::Covers(const Supplies& need) const
    {
        return m_oxygen >= need.m_oxygen && m_food >= need.m_food && m_parts >= need.m_parts
            && m_energy >= need.m_energy;
    }

    std::ostream& operator<<(std::ostream& out, const Supplies& supplies)
    {
        // Друг класса: читает закрытые поля напрямую
        return out << "кислород " << supplies.m_oxygen << ", провизия " << supplies.m_food << ", детали "
            << supplies.m_parts << ", энергия " << supplies.m_energy;
    }

} // namespace space_station
