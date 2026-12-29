#pragma once

#include "ships/ship.hpp"

namespace space_station
{

    // Пиратский челнок: бьёт по отсеку и забирает провизию, если его не остановить
    class PirateShip final : public Ship
    {
    private:
        int m_strength{ 0 };

    public:
        PirateShip(std::string callSign, int strength, const GameContext& context);

        [[nodiscard]] int GetStrength() const
        {
            return m_strength;
        }

        [[nodiscard]] std::string GetKind() const override
        {
            return "пиратский челнок";
        }

        [[nodiscard]] std::string GetGreeting() const override;
        [[nodiscard]] std::vector<ShipAction> GetActions() override;

    private:
        [[nodiscard]] int GetShieldPower() const;

        // Поднять щит можно попробовать всегда. Если энергии нет или отсек разрушен,
        // защита не срабатывает и пираты бьют в полную силу.
        void Defend();
        void PayBribe(const Supplies& bribe);
        void Attack(int absorbed);
    };

} // namespace space_station
