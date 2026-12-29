#include "oxygen_tank.hpp"
#include "station_errors.hpp"
#include <iostream>
#include <stdexcept>

namespace space_station
{

    OxygenTank::OxygenTank(int capacity, double initialLevel)
        : m_oxygenLevel{ initialLevel }
        , m_capacity{ capacity }
    {
        std::cout << "[OxygenTank] Создан баллон емкостью " << m_capacity
            << " с уровнем кислорода " << m_oxygenLevel << "%\n";
    }

    OxygenTank::~OxygenTank() noexcept
    {
        std::cout << "[OxygenTank] Уничтожен баллон (емкость: " << m_capacity << ")\n";
    }

    void OxygenTank::ConsumeOxygen(double amount)
    {
        // Отрицательный расход — ошибка программиста: std::invalid_argument
        if (amount < 0)
        {
            throw std::invalid_argument{ "ConsumeOxygen: расход не может быть отрицательным" };
        }

        // Правило: нельзя израсходовать больше, чем осталось.
        // Проверка — до изменения уровня, поэтому при исключении баллон не меняется (строгая гарантия)
        if (m_oxygenLevel - amount < 0)
        {
            throw NotEnoughResource{ "кислород (%)", amount, m_oxygenLevel };
        }

        m_oxygenLevel -= amount;
        std::cout << "[OxygenTank] Израсходовано " << amount << "%. Остаток: " << m_oxygenLevel << "%\n";
    }

    void OxygenTank::Refill()
    {
        m_oxygenLevel = kMaxLevel; // уровень хранится в процентах, поэтому полный баллон — 100%
        std::cout << "[OxygenTank] Баллон полностью заправлен. Уровень: " << m_oxygenLevel << "%\n";
    }

} // namespace space_station
