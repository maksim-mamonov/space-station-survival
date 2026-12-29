#pragma once

#include "base_module.hpp"
#include "i_activatable.hpp"
#include "oxygen_tank.hpp"
#include <memory>
#include <string>
#include <string_view>

namespace space_station
{

    // Модуль жизнеобеспечения является отсеком станции (состояние и поведение от BaseModule)
    // и выполняет контракт IActivatable — его можно включить.
    // Множественное наследование: один базовый класс с полями плюс интерфейс без полей.
    class LifeSupportModule : public BaseModule, public IActivatable
    {
    private:
        bool m_isActive{ false };

        // Агрегация: модуль пользуется внешним баллоном, но не владеет им.
        // При копировании модуля копируется только ссылка — обе копии
        // работают с одним и тем же баллоном (поверхностная копия).
        std::weak_ptr<OxygenTank> m_oxygenTank{};

    public:
        static constexpr int ENERGY_USAGE = 3;

        LifeSupportModule();
        LifeSupportModule(std::string_view name, std::shared_ptr<PowerCircuit> circuit);

        // Правило пяти: конструкторы копирования и перемещения выводят сообщения,
        // поэтому написаны все пять операций
        LifeSupportModule(const LifeSupportModule& other);
        LifeSupportModule(LifeSupportModule&& other) noexcept;
        LifeSupportModule& operator=(const LifeSupportModule& other);
        LifeSupportModule& operator=(LifeSupportModule&& other) noexcept;
        ~LifeSupportModule() noexcept override;

        [[nodiscard]] int GetEnergyUsage() const override
        {
            return ENERGY_USAGE;
        }

        [[nodiscard]] std::unique_ptr<BaseModule> Clone() const override;

        // Дополняет описание базового класса
        [[nodiscard]] std::string Describe() const override;

        // Метод агрегации: подключение внешнего баллона (владелец остаётся снаружи)
        void ConnectOxygenTank(const std::shared_ptr<OxygenTank>& tank);

        // Контракт IActivatable
        void Activate(int& stationEnergy) override;
        void Deactivate() override;

        [[nodiscard]] bool IsActive() const override
        {
            return m_isActive;
        }

        [[nodiscard]] int GetActivationCost() const override
        {
            return ENERGY_USAGE;
        }

        [[nodiscard]] std::string GetSystemName() const override
        {
            return "жизнеобеспечение «" + GetName() + "»";
        }

        // Содержательные методы. Нарушение правил — исключения StationError и его наследники.
        void StartModule();
        void ConsumeModuleOxygen(double amount);

        [[nodiscard]] bool HasOxygenTank() const
        {
            return !m_oxygenTank.expired();
        }
    };

} // namespace space_station
