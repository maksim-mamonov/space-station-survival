#pragma once

#include "base_module.hpp"
#include "oxygen_tank.hpp"
#include <memory>
#include <string>
#include <string_view>

namespace space_station
{

    // Модуль жизнеобеспечения является отсеком станции.
    class LifeSupportModule : public BaseModule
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
        ~LifeSupportModule() override;

        [[nodiscard]] int GetEnergyUsage() const override
        {
            return ENERGY_USAGE;
        }

        [[nodiscard]] std::unique_ptr<BaseModule> Clone() const override;

        // Дополняет описание базового класса
        [[nodiscard]] std::string Describe() const override;

        // Метод агрегации: подключение внешнего баллона (владелец остаётся снаружи)
        void ConnectOxygenTank(const std::shared_ptr<OxygenTank>& tank);

        // Содержательные методы
        void StartModule();
        void ConsumeModuleOxygen(double amount);

        [[nodiscard]] bool IsActive() const
        {
            return m_isActive;
        }

        [[nodiscard]] bool HasOxygenTank() const
        {
            return !m_oxygenTank.expired();
        }
    };

} // namespace space_station
