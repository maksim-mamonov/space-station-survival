#include "ships/trader_ship.hpp"
#include <format>
#include <utility>

namespace space_station
{

    std::string TradeOffer::ToString() const
    {
        return std::format("отдать: {}, получить: {}", price.ToString(), goods.ToString());
    }

    TraderShip::TraderShip(std::string callSign, std::vector<TradeOffer> offers, const GameContext& context)
        : Ship{ std::move(callSign), context }
        , m_offers{ std::move(offers) }
    {
    }

    std::vector<TradeOffer> TraderShip::RollOffers(IRandomSource& random)
    {
        std::vector<TradeOffer> catalog{
            { { .parts = 4 }, { .food = 9 } },
            { { .parts = 4 }, { .energy = 9 } },
            { { .food = 7 }, { .parts = 5 } },
            { { .food = 6 }, { .medicine = 2 } },
            { { .energy = 6 }, { .oxygen = 12 } },
            { { .energy = 5 }, { .medicine = 2 } },
            { { .oxygen = 9 }, { .energy = 8 } },
        };

        std::vector<TradeOffer> offers{};
        while (offers.size() < OFFERS_PER_VISIT)
        {
            const TradeOffer offer = random.Pick(catalog);
            std::erase(catalog, offer);
            offers.push_back(offer);
        }
        return offers;
    }

    std::vector<ShipAction> TraderShip::GetActions()
    {
        std::vector<ShipAction> actions{};
        for (const TradeOffer& offer : m_offers)
        {
            // offer захвачен по значению: после обмена он исчезнет из m_offers
            ShipAction action{ "Обмен — " + offer.ToString(), [this, offer] { Trade(offer); }, std::nullopt };
            if (!Station().GetStock().Covers(offer.price))
            {
                action.blockReason = "нечем платить";
            }
            actions.push_back(std::move(action));
        }
        actions.push_back({ "Отпустить торговца", [this] { SayGoodbye(); }, std::nullopt });
        return actions;
    }

    void TraderShip::Trade(const TradeOffer& offer)
    {
        Station().Spend(offer.price);
        Station().Receive(offer.goods);
        std::erase(m_offers, offer);
        Log().Good(std::format("Обмен с «{}»: отдано: {}, получено: {}.", GetCallSign(), offer.price.ToString(),
            offer.goods.ToString()));
        if (m_offers.empty())
        {
            SayGoodbye();
        }
    }

    void TraderShip::SayGoodbye()
    {
        Log().Info(std::format("Торговец «{}» улетел.", GetCallSign()));
        Leave();
    }

} // namespace space_station
