#pragma once

#include "ships/ship.hpp"

namespace space_station
{

    // Спасательный челнок: за энергию на стыковку забирает всех живых — это победа
    class RescueShuttle final : public Ship
    {
    private:
        int m_energyNeeded{ 0 };

    public:
        RescueShuttle(std::string callSign, int energyNeeded, const GameContext& context);

        [[nodiscard]] std::string GetKind() const override
        {
            return "спасательный челнок";
        }

        [[nodiscard]] std::string GetGreeting() const override;
        [[nodiscard]] std::vector<ShipAction> GetActions() override;

    private:
        void Dock();
        void Postpone();
    };

} // namespace space_station
