#include "space_station.hpp"
#include "station_errors.hpp"
#include <iostream>
#include <stdexcept>
#include <utility>

namespace space_station
{

    SpaceStation::SpaceStation(std::string_view stationName, std::string_view moduleName, int crew, int food,
        std::unique_ptr<IRationPolicy> rationPolicy)
        : m_stationName{ stationName }
        // Создаем часть (композиция) в списке инициализации; у модуля станции свой главный контур
        , m_lifeSupport{ moduleName, std::make_shared<PowerCircuit>("ГЛАВНЫЙ", 50) }
        , m_crew{ crew }
        , m_food{ food }
        , m_rationPolicy{ std::move(rationPolicy) }
    {
        if (!m_rationPolicy)
        {
            throw std::invalid_argument{ "SpaceStation: не задано правило пайка" };
        }
        std::cout << "[SpaceStation] Космическая станция \"" << m_stationName << "\" построена. Экипаж: "
            << m_crew << ", провизия: " << m_food << ", паёк: " << m_rationPolicy->GetName() << "\n";
    }

    SpaceStation::~SpaceStation() noexcept
    {
        std::cout << "[SpaceStation] Космическая станция \"" << m_stationName << "\" уничтожена (сдано на утилизацию).\n";
        // При вызове этого деструктора автоматически вызовется деструктор m_lifeSupport (композиция).
    }

    void SpaceStation::ConnectOxygenTank(const std::shared_ptr<OxygenTank>& tank)
    {
        m_lifeSupport.ConnectOxygenTank(tank);
    }

    void SpaceStation::SetRationPolicy(std::unique_ptr<IRationPolicy> rationPolicy)
    {
        if (!rationPolicy)
        {
            throw std::invalid_argument{ "SetRationPolicy: пустое правило пайка" };
        }
        m_rationPolicy = std::move(rationPolicy);
        std::cout << "[SpaceStation] Новое правило пайка: " << m_rationPolicy->GetName() << "\n";
    }

    void SpaceStation::ActivateStation()
    {
        std::cout << "[SpaceStation] Инициирован запуск систем станции \"" << m_stationName << "\"...\n";
        m_lifeSupport.StartModule();
    }

    void SpaceStation::RunDay()
    {
        const double oxygen = m_rationPolicy->OxygenPerDay(m_crew);
        const int food = m_rationPolicy->FoodPerDay(m_crew);
        std::cout << "[SpaceStation] Сутки " << m_day + 1 << " (" << m_rationPolicy->GetName() << "): нужно "
            << oxygen << "% кислорода и " << food << " ед. провизии на " << m_crew << " чел.\n";

        // Сначала все проверки, потом изменения: при исключении станция остаётся как была
        if (food > m_food)
        {
            throw NotEnoughResource{ "провизия", static_cast<double>(food), static_cast<double>(m_food) };
        }
        m_lifeSupport.ConsumeModuleOxygen(oxygen); // может бросить — провизия ещё не списана

        m_food -= food;
        ++m_day;
        std::cout << "[SpaceStation] Сутки " << m_day << " прожиты. Провизии осталось: " << m_food << "\n";
    }

} // namespace space_station
