#include "crew/survivor.hpp"
#include <algorithm>
#include <stdexcept>
#include <utility>

namespace space_station
{

    Survivor::Survivor(std::string name, Profession profession, int maxHealth)
        : Survivor{ std::move(name), profession, maxHealth, maxHealth, Status::eHealthy }
    {
    }

    Survivor::Survivor(std::string name, Profession profession, int maxHealth, int health, Status status)
        : m_name{ std::move(name) }
        , m_profession{ profession }
        , m_maxHealth{ maxHealth }
        , m_health{ health }
        , m_status{ status }
    {
        if (maxHealth <= 0 || health < 0 || health > maxHealth || (health == 0) != (status == Status::eDead))
        {
            throw std::invalid_argument{ "Survivor: недопустимое состояние выжившего «" + m_name + "»" };
        }
    }

    void Survivor::LoseHealth(int amount)
    {
        if (amount < 0)
        {
            throw std::invalid_argument{ "LoseHealth: урон не может быть отрицательным" };
        }

        m_health = std::max(0, m_health - amount);
        if (m_health == 0)
        {
            m_status = Status::eDead;
            m_assignment = Rest{};
        }
    }

    void Survivor::Wound(int damage)
    {
        LoseHealth(damage);
        if (IsAlive())
        {
            m_status = Status::eWounded;
        }
    }

    void Survivor::Heal(int amount)
    {
        if (amount < 0)
        {
            throw std::invalid_argument{ "Heal: лечение не может быть отрицательным" };
        }

        if (IsAlive())
        {
            m_health = std::min(m_maxHealth, m_health + amount);
        }
    }

    void Survivor::Cure(int amount)
    {
        Heal(amount);
        if (IsAlive())
        {
            m_status = Status::eHealthy;
        }
    }

} // namespace space_station
