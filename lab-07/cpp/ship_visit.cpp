#include "ship_visit.hpp"
#include <sstream>

namespace space_station
{

    std::string ResolveVisit(const ShipVisit& visit, Supplies& stock)
    {
        // stock захвачен по ссылке: лямбды вызываются здесь же и ссылку не переживут.
        // Если не обработать один из видов визита, код не скомпилируется.
        return std::visit(Overloaded{
            [&stock](const PirateRaid& raid) {
                std::ostringstream text{};
                text << "пираты: урон отсеку " << raid.damage;
                if (stock.Covers(raid.stolen))
                {
                    stock -= raid.stolen;
                    text << ", украдено: " << raid.stolen;
                }
                else
                {
                    text << ", красть нечего";
                }
                return text.str();
            },
            [&stock](const TradeOffer& offer) {
                std::ostringstream text{};
                if (!stock.Covers(offer.price))
                {
                    text << "торговец: обмен невозможен, нужно: " << offer.price;
                    return text.str();
                }
                stock -= offer.price;
                stock += offer.goods;
                text << "торговец: обмен состоялся, получено: " << offer.goods;
                return text.str();
            },
            [&stock](const RescueOffer& offer) {
                std::ostringstream text{};
                const Supplies need{ 0, 0, 0, offer.energyNeeded };
                if (!stock.Covers(need))
                {
                    text << "спасатели: для стыковки не хватает энергии, нужно " << offer.energyNeeded;
                    return text.str();
                }
                stock -= need;
                text << "спасатели: стыковка за " << offer.energyNeeded << " ед. энергии, экипаж эвакуирован";
                return text.str();
            },
        }, visit);
    }

} // namespace space_station
