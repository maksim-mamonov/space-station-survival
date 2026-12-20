#pragma once

#include "base_module.hpp"
#include "i_activatable.hpp"
#include <memory>
#include <string>
#include <string_view>

namespace space_station
{

    // Защитный отсек является отсеком станции.
    // final: у защитного отсека нет разновидностей, наследоваться от него незачем.
    // Множественное наследование: BaseModule (состояние) + IActivatable (контракт).
    class DefenseModule final : public BaseModule, public IActivatable
    {
    private:
        int m_shieldStrength{ 0 };
        bool m_isShieldUp{ false };

    public:
        static constexpr int ENERGY_USAGE = 5;

        DefenseModule(std::string_view name, std::shared_ptr<PowerCircuit> circuit, int shieldStrength);

        // Своих ресурсов у наследника нет: копирование и перемещение по умолчанию
        // (глубокую копию контура делает базовый класс). Деструктор написан только
        // ради сообщения, поэтому остальные операции явно возвращены = default.
        DefenseModule(const DefenseModule& other) = default;
        DefenseModule(DefenseModule&& other) noexcept = default;
        DefenseModule& operator=(const DefenseModule& other) = default;
        DefenseModule& operator=(DefenseModule&& other) noexcept = default;
        ~DefenseModule() noexcept override;

        [[nodiscard]] int GetEnergyUsage() const override
        {
            return ENERGY_USAGE;
        }

        [[nodiscard]] std::unique_ptr<BaseModule> Clone() const override;

        // Полностью заменяет описание базового класса
        [[nodiscard]] std::string Describe() const override;

        // Скрывает (а не переопределяет) невиртуальный BaseModule::GetKind().
        // Через ссылку на BaseModule всё равно вызовется версия базового класса.
        [[nodiscard]] std::string GetKind() const
        {
            return "защитный отсек";
        }

        // Контракт IActivatable. Сценарий «атака пиратов»: щит поднимается,
        // только если хватает энергии, иначе — NotEnoughResource.
        void Activate(int& stationEnergy) override;
        void Deactivate() override;

        [[nodiscard]] bool IsActive() const override
        {
            return m_isShieldUp;
        }

        [[nodiscard]] int GetActivationCost() const override
        {
            return ENERGY_USAGE;
        }

        [[nodiscard]] std::string GetSystemName() const override
        {
            return "щит «" + GetName() + "»";
        }

        [[nodiscard]] int GetShieldStrength() const
        {
            return m_shieldStrength;
        }
    };

} // namespace space_station
