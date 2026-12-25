#include "defense_module.hpp"
#include "station_errors.hpp"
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

    DefenseModule::~DefenseModule() noexcept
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
        const std::string state = IsDestroyed() ? "РАЗРУШЕН" : (m_isShieldUp ? "щит поднят" : "готов к бою");
        return "ЗАЩИТА " + Header() + " — щит " + std::to_string(m_shieldStrength) + " ед., " + state;
    }

    void DefenseModule::Activate(int& stationEnergy)
    {
        EnsureOperational("Подъём щита"); // ModuleDestroyed

        if (stationEnergy < ENERGY_USAGE)
        {
            throw NotEnoughResource{ "энергия", ENERGY_USAGE, static_cast<double>(stationEnergy) };
        }

        stationEnergy -= ENERGY_USAGE;
        m_isShieldUp = true;
        std::cout << "[DefenseModule] Щит \"" << GetName() << "\" поднят (" << m_shieldStrength
            << " ед.). Осталось энергии: " << stationEnergy << "\n";
    }

    void DefenseModule::Deactivate()
    {
        m_isShieldUp = false;
        std::cout << "[DefenseModule] Щит \"" << GetName() << "\" опущен\n";
    }

} // namespace space_station
