#pragma once

#include "ships/ship.hpp"
#include <memory>
#include <vector>

namespace space_station
{

    // Случайное происшествие в начале суток
    class GameEvent
    {
    public:
        virtual ~GameEvent() = default;

        // Чем больше вес, тем чаще событие
        [[nodiscard]] virtual int GetWeight() const = 0;
        [[nodiscard]] virtual bool IsBad() const = 0;

        [[nodiscard]] virtual bool CanHappen(const SpaceStation& /*station*/) const
        {
            return true;
        }

        virtual void Apply(const GameContext& context) const = 0;
    };

    // Все виды событий. Новое событие — новый класс и строка в этом списке.
    [[nodiscard]] const std::vector<std::unique_ptr<const GameEvent>>& AllEvents();

} // namespace space_station
