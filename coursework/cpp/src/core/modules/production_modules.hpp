#pragma once

#include "modules/base_module.hpp"
#include "modules/i_activatable.hpp"

namespace space_station
{

    // Производственный отсек: базовая выработка, прибавка за каждого работника
    // и ещё одна — за специалиста. Наследники задают только числа и ресурс.
    class ProductionModule : public BaseModule
    {
    public:
        [[nodiscard]] bool AcceptsWorkers() const override
        {
            return true;
        }

        [[nodiscard]] virtual Profession GetSpecialist() const = 0;

    protected:
        using BaseModule::BaseModule;

    private:
        [[nodiscard]] virtual Supplies BaseOutput() const = 0;
        [[nodiscard]] virtual Supplies PerWorker() const = 0;
        [[nodiscard]] virtual Supplies SpecialistBonus() const = 0;

        [[nodiscard]] Supplies Produce(const Workers& workers) const final;
    };

    // Реактор: даёт энергию, сам её не потребляет
    class ReactorModule final : public ProductionModule
    {
    public:
        explicit ReactorModule(std::string serial);

        [[nodiscard]] int GetEnergyUsage() const override
        {
            return 0;
        }

        [[nodiscard]] std::string GetPurpose() const override
        {
            return "энергия";
        }

        [[nodiscard]] Profession GetSpecialist() const override
        {
            return Profession::eEngineer;
        }

    private:
        [[nodiscard]] Supplies BaseOutput() const override
        {
            return { .energy = 4 };
        }

        [[nodiscard]] Supplies PerWorker() const override
        {
            return { .energy = 2 };
        }

        [[nodiscard]] Supplies SpecialistBonus() const override
        {
            return { .energy = 1 };
        }
    };

    // Жизнеобеспечение: кислород. Можно выключить, чтобы сберечь энергию.
    class LifeSupportModule final : public ProductionModule, public IActivatable
    {
    private:
        bool m_isActive{ true };

    public:
        explicit LifeSupportModule(std::string serial);

        [[nodiscard]] int GetEnergyUsage() const override
        {
            return 3;
        }

        [[nodiscard]] std::string GetPurpose() const override
        {
            return "кислород";
        }

        [[nodiscard]] Profession GetSpecialist() const override
        {
            return Profession::eEngineer;
        }

        [[nodiscard]] bool IsRunning() const override
        {
            return BaseModule::IsRunning() && m_isActive;
        }

        [[nodiscard]] bool IsActive() const override
        {
            return m_isActive;
        }

        [[nodiscard]] int GetActivationCost() const override
        {
            return 0;
        }

        void Activate(SpaceStation& station) override;

        void Deactivate() override
        {
            m_isActive = false;
        }

        void RestoreState(int durability, bool isDestroyed, bool isActive) override;

    private:
        [[nodiscard]] Supplies BaseOutput() const override
        {
            return { .oxygen = 3 };
        }

        [[nodiscard]] Supplies PerWorker() const override
        {
            return { .oxygen = 3 };
        }

        [[nodiscard]] Supplies SpecialistBonus() const override
        {
            return { .oxygen = 1 };
        }
    };

    // Оранжерея: провизия
    class GreenhouseModule final : public ProductionModule
    {
    public:
        explicit GreenhouseModule(std::string serial);

        [[nodiscard]] int GetEnergyUsage() const override
        {
            return 1;
        }

        [[nodiscard]] std::string GetPurpose() const override
        {
            return "провизия";
        }

        [[nodiscard]] Profession GetSpecialist() const override
        {
            return Profession::eBotanist;
        }

    private:
        [[nodiscard]] Supplies BaseOutput() const override
        {
            return { .food = 2 };
        }

        [[nodiscard]] Supplies PerWorker() const override
        {
            return { .food = 3 };
        }

        [[nodiscard]] Supplies SpecialistBonus() const override
        {
            return { .food = 1 };
        }
    };

} // namespace space_station
