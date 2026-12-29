#pragma once

#include "ships/ship.hpp"

namespace space_station
{

    // Обмен: что отдать и что получить
    struct TradeOffer
    {
        Supplies price{};
        Supplies goods{};

        bool operator==(const TradeOffer& other) const = default;

        [[nodiscard]] std::string ToString() const;
    };

    // Торговец: каждое предложение действует один раз за визит
    class TraderShip final : public Ship
    {
    private:
        std::vector<TradeOffer> m_offers{};

    public:
        static constexpr std::size_t OFFERS_PER_VISIT = 3;

        TraderShip(std::string callSign, std::vector<TradeOffer> offers, const GameContext& context);

        // Случайные предложения без повторов
        [[nodiscard]] static std::vector<TradeOffer> RollOffers(IRandomSource& random);

        [[nodiscard]] std::string GetKind() const override
        {
            return "торговец";
        }

        [[nodiscard]] std::string GetGreeting() const override
        {
            return "Привет, станция! Меняю товар на товар, в долг не даю.";
        }

        [[nodiscard]] std::vector<ShipAction> GetActions() override;

    private:
        void Trade(const TradeOffer& offer);
        void SayGoodbye();
    };

} // namespace space_station
