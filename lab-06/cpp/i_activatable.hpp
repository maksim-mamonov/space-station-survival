#pragma once

#include <string>

namespace space_station
{

    // Интерфейс «система, которую можно включить».
    // Включение тратит энергию станции; включённая система выполняет свою функцию.
    // Умеют это не все отсеки: склад пассивен, его включать незачем.
    // Только чисто виртуальные методы и виртуальный деструктор, полей нет.
    class IActivatable
    {
    public:
        virtual ~IActivatable() = default;

        // Включить систему, списав энергию со станции.
        // Бросает NotEnoughResource, если энергии мало, и ModuleDestroyed, если отсек разрушен.
        virtual void Activate(int& stationEnergy) = 0;
        virtual void Deactivate() = 0;

        [[nodiscard]] virtual bool IsActive() const = 0;
        [[nodiscard]] virtual int GetActivationCost() const = 0; // энергии на включение
        [[nodiscard]] virtual std::string GetSystemName() const = 0;
    };

} // namespace space_station
