#include "ships/rescue_shuttle.hpp"
#include <format>
#include <utility>

namespace space_station
{

    RescueShuttle::RescueShuttle(std::string callSign, int energyNeeded, const GameContext& context)
        : Ship{ std::move(callSign), context }
        , m_energyNeeded{ energyNeeded }
    {
    }

    std::string RescueShuttle::GetGreeting() const
    {
        return std::format("Готовы забрать экипаж. Для стыковки нужно {} энергии.", m_energyNeeded);
    }

    std::vector<ShipAction> RescueShuttle::GetActions()
    {
        const int energy = Station().GetStock().energy;
        std::optional<std::string> notEnough{};
        if (energy < m_energyNeeded)
        {
            notEnough = std::format("в наличии {}", energy);
        }

        return {
            { std::format("Передать {} энергии и эвакуироваться", m_energyNeeded), [this] { Dock(); }, notEnough },
            { "Попросить вернуться позже", [this] { Postpone(); }, std::nullopt },
        };
    }

    void RescueShuttle::Dock()
    {
        Station().Spend({ .energy = m_energyNeeded });
        Station().Evacuate();
        Log().Good(std::format("Стыковка с «{}» успешна, все живые перешли на борт.", GetCallSign()));
        Leave();
    }

    void RescueShuttle::Postpone()
    {
        Log().Info(std::format("«{}» ушёл на новый круг и вернётся позже.", GetCallSign()));
        Leave();
    }

} // namespace space_station
