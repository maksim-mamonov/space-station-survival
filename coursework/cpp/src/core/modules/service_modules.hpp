#pragma once

#include "modules/base_module.hpp"
#include "modules/i_activatable.hpp"

namespace space_station
{

    // Медотсек: лечит раненых, тратя по единице медикаментов
    class MedicalModule final : public BaseModule
    {
    public:
        static constexpr int HEAL_AMOUNT = 25;
        static constexpr int DOCTOR_BONUS = 20;
        static constexpr Supplies TREATMENT_COST{ .medicine = 1 };

        explicit MedicalModule(std::string serial);

        [[nodiscard]] int GetEnergyUsage() const override
        {
            return 0;
        }

        [[nodiscard]] std::string GetPurpose() const override
        {
            return "лечение раненых";
        }

        // «Ранен» → «Здоров». Здоровый врач на станции лечит лучше.
        void Treat(Survivor& patient, bool hasDoctor) const;
    };

    // Защитный отсек: щит поднимают при атаке пиратов, к концу суток он опускается
    class DefenseModule final : public BaseModule, public IActivatable
    {
    private:
        bool m_isActive{ false };

    public:
        static constexpr int SHIELD_STRENGTH = 25;
        static constexpr int GUARD_BONUS = 10;

        explicit DefenseModule(std::string serial);

        [[nodiscard]] int GetEnergyUsage() const override
        {
            return 0;
        }

        [[nodiscard]] std::string GetPurpose() const override
        {
            return "щит от пиратов";
        }

        [[nodiscard]] bool IsActive() const override
        {
            return m_isActive;
        }

        [[nodiscard]] int GetActivationCost() const override
        {
            return 5;
        }

        void Activate(SpaceStation& station) override;

        void Deactivate() override
        {
            m_isActive = false;
        }
    };

    // Склад: задаёт, сколько припасов каждого вида помещается на станции
    class StorageModule final : public BaseModule
    {
    public:
        static constexpr int FULL_CAPACITY = 60;
        static constexpr int EMERGENCY_CAPACITY = 25;

        explicit StorageModule(std::string serial);

        [[nodiscard]] int GetCapacity() const
        {
            return IsDestroyed() ? EMERGENCY_CAPACITY : FULL_CAPACITY;
        }

        [[nodiscard]] int GetEnergyUsage() const override
        {
            return 0;
        }

        [[nodiscard]] std::string GetPurpose() const override;
    };

} // namespace space_station
