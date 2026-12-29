#pragma once

#include "base_module.hpp"
#include <memory>
#include <string>
#include <string_view>

namespace space_station
{

    // Защитный отсек является отсеком станции.
    // final: у защитного отсека нет разновидностей, наследоваться от него незачем.
    class DefenseModule final : public BaseModule
    {
    private:
        int m_shieldStrength{ 0 };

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
        ~DefenseModule() override;

        [[nodiscard]] int GetEnergyUsage() const override
        {
            return ENERGY_USAGE;
        }

        [[nodiscard]] std::unique_ptr<BaseModule> Clone() const override;

        // Полностью заменяет описание базового класса
        [[nodiscard]] std::string Describe() const override;

        // Сценарий «атака пиратов»: щит поднимается, только если хватает энергии
        bool Activate(int& stationEnergy) const;

        [[nodiscard]] int GetShieldStrength() const
        {
            return m_shieldStrength;
        }
    };

} // namespace space_station
