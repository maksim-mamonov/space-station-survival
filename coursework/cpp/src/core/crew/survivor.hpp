#pragma once

#include "crew/assignment.hpp"
#include <string>

namespace space_station
{

    enum class Profession
    {
        eEngineer,
        eDoctor,
        ePilot,
        eGuard,
        eBotanist,
    };

    enum class Status
    {
        eHealthy,
        eWounded,
        eDead,
    };

    // Выживший. Здоровье и статус меняются только методами, которые соблюдают правила.
    class Survivor
    {
    private:
        std::string m_name{};
        Profession m_profession{ Profession::eEngineer };
        int m_maxHealth{ DEFAULT_MAX_HEALTH };
        int m_health{ DEFAULT_MAX_HEALTH };
        Status m_status{ Status::eHealthy };

        // У выжившего ровно одно задание, поэтому занятых не больше, чем живых
        Assignment m_assignment{ Rest{} };

    public:
        static constexpr int DEFAULT_MAX_HEALTH = 100;

        Survivor(std::string name, Profession profession, int maxHealth = DEFAULT_MAX_HEALTH);

        // Восстановление из сохранения; std::invalid_argument, если состояние недопустимо
        Survivor(std::string name, Profession profession, int maxHealth, int health, Status status);

        [[nodiscard]] const std::string& GetName() const
        {
            return m_name;
        }

        [[nodiscard]] Profession GetProfession() const
        {
            return m_profession;
        }

        [[nodiscard]] int GetMaxHealth() const
        {
            return m_maxHealth;
        }

        [[nodiscard]] int GetHealth() const
        {
            return m_health;
        }

        [[nodiscard]] Status GetStatus() const
        {
            return m_status;
        }

        [[nodiscard]] const Assignment& GetAssignment() const
        {
            return m_assignment;
        }

        // Занят ли заданием вида T: survivor.IsDoing<Rest>()
        template <typename T>
        [[nodiscard]] bool IsDoing() const
        {
            return std::holds_alternative<T>(m_assignment);
        }

        [[nodiscard]] bool IsAlive() const
        {
            return m_status != Status::eDead;
        }

        [[nodiscard]] bool IsHealthy() const
        {
            return m_status == Status::eHealthy;
        }

        // Навык работает, только пока выживший здоров
        [[nodiscard]] bool HasSkill(Profession profession) const
        {
            return IsHealthy() && m_profession == profession;
        }

        void LoseHealth(int amount);
        void Wound(int damage);

        // Здоровье не превышает максимума; погибшего вылечить нельзя
        void Heal(int amount);

        // Полный курс в медотсеке: «Ранен» → «Здоров»
        void Cure(int amount);

    private:
        // Задание меняет только станция: она проверяет правила, общие для всего экипажа
        friend class SpaceStation;
    };

} // namespace space_station
