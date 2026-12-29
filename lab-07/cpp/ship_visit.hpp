#pragma once

#include "supplies.hpp"
#include <string>
#include <variant>

namespace space_station
{

    // Визит корабля бывает ровно одного из трёх видов, и у каждого свои данные.

    // Пираты: чем бьют и сколько припасов забирают
    struct PirateRaid
    {
        int damage{ 0 };
        Supplies stolen{};
    };

    // Торговец: что отдать и что получить
    struct TradeOffer
    {
        Supplies price{};
        Supplies goods{};
    };

    // Спасательный челнок: сколько энергии нужно для стыковки
    struct RescueOffer
    {
        int energyNeeded{ 0 };
    };

    using ShipVisit = std::variant<PirateRaid, TradeOffer, RescueOffer>;

    // Собирает несколько лямбд в один функциональный объект для std::visit:
    // operator() каждой лямбды становится перегрузкой
    template <typename... Handlers>
    struct Overloaded : Handlers...
    {
        using Handlers::operator()...;
    };

    template <typename... Handlers>
    Overloaded(Handlers...) -> Overloaded<Handlers...>;

    // Чем закончился визит. Запас меняется по правилам: торговля — только если есть чем платить,
    // эвакуация — только если хватает энергии.
    [[nodiscard]] std::string ResolveVisit(const ShipVisit& visit, Supplies& stock);

} // namespace space_station
