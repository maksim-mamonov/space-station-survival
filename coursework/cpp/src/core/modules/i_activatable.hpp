#pragma once

namespace space_station
{

    class SpaceStation;

    // Интерфейс: система, которую можно включать и выключать. Умеют это не все отсеки.
    class IActivatable
    {
    public:
        virtual ~IActivatable() = default;

        [[nodiscard]] virtual bool IsActive() const = 0;

        // Энергии на само включение (кроме суточного потребления)
        [[nodiscard]] virtual int GetActivationCost() const = 0;

        // Бросает ModuleDestroyed или NotEnoughResource
        virtual void Activate(SpaceStation& station) = 0;
        virtual void Deactivate() = 0;
    };

} // namespace space_station
