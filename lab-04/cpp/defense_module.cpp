#include "defense_module.hpp"
#include <iostream>
#include <utility>

namespace space_station
{

    DefenseModule::DefenseModule(std::string_view name, std::shared_ptr<PowerCircuit> circuit, int shieldStrength)
        : BaseModule{ name, std::move(circuit) } // сначала — базовая часть
        , m_shieldStrength{ shieldStrength }     // затем — поля наследника
    {
        std::cout << "[DefenseModule] Конструктор с параметрами: " << GetName()
            << ", щит " << m_shieldStrength << "\n";
    }

    DefenseModule::~DefenseModule()
    {
        std::cout << "[DefenseModule] ~DefenseModule: "
            << (GetName().empty() ? "пустой объект" : GetName()) << "\n";
    }

    std::unique_ptr<BaseModule> DefenseModule::Clone() const
    {
        return std::make_unique<DefenseModule>(*this);
    }

    std::string DefenseModule::Describe() const
    {
        // Без вызова BaseModule::Describe(): у защитного отсека своё описание.
        // Из базового класса берётся только protected-заголовок Header().
        const std::string state = IsDestroyed() ? "РАЗРУШЕН" : "готов к бою";
        return "ЗАЩИТА " + Header() + " — щит " + std::to_string(m_shieldStrength) + " ед., " + state;
    }

    bool DefenseModule::Activate(int& stationEnergy) const
    {
        if (!EnsureOperational("Подъём щита"))
        {
            return false;
        }

        if (stationEnergy < ENERGY_USAGE)
        {
            std::cout << "[DefenseModule Error] Активация защиты провалилась: нужно " << ENERGY_USAGE
                << " ед. энергии, в наличии " << stationEnergy << "\n";
            return false;
        }

        stationEnergy -= ENERGY_USAGE;
        std::cout << "[DefenseModule] Щит \"" << GetName() << "\" поднят (" << m_shieldStrength
            << " ед.). Осталось энергии: " << stationEnergy << "\n";
        return true;
    }

} // namespace space_station
