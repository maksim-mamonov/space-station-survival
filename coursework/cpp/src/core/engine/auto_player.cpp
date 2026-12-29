#include "engine/auto_player.hpp"
#include "crew/expedition.hpp"
#include "ships/pirate_ship.hpp"
#include "ships/rescue_shuttle.hpp"
#include <algorithm>
#include <array>
#include <memory>
#include <ranges>

namespace space_station
{

    namespace
    {
        constexpr int LOW_RESERVE_DAYS = 4;
        constexpr int REPAIR_THRESHOLD = 55;

        int GetPlanningOrder(const Survivor* survivor)
        {
            switch (survivor->GetProfession())
            {
            case Profession::eEngineer:
                return 0; // ремонт достаётся тому, кто чинит лучше
            case Profession::eBotanist:
                return 1;
            case Profession::eGuard:
                return 2;
            case Profession::ePilot:
                return 3;
            case Profession::eDoctor:
                break;
            }
            return 4;
        }

        double GetDays(int stock, int alive)
        {
            return stock / (2.0 * alive);
        }
    } // namespace

    template <typename Task>
    int AutoPlayer::CountDoing() const
    {
        return static_cast<int>(std::ranges::count_if(
            Station().GetAlive(), [](const Survivor* survivor) { return survivor->IsDoing<Task>(); }));
    }

    ShipAction AutoPlayer::ChooseShipAction() const
    {
        Ship* const ship = m_session.GetShip();
        const std::vector<ShipAction> actions = ship->GetActions();

        if (dynamic_cast<const RescueShuttle*>(ship) != nullptr)
        {
            return *std::ranges::find_if(actions, &ShipAction::IsAvailable);
        }

        if (const auto* const pirates = dynamic_cast<const PirateShip*>(ship))
        {
            const auto& defense = Station().Find<DefenseModule>();
            const bool canDefend = !defense.IsDestroyed() && Stock().energy >= defense.GetActivationCost();
            if (canDefend || !actions[1].IsAvailable())
            {
                return actions[0];
            }
            return pirates->GetStrength() > 20 ? actions[1] : actions[2];
        }

        // Торговец. Меняться, только если после самого дорогого обмена останется запас.
        const auto offers = actions | std::views::take(actions.size() - 1);
        const auto offer = std::ranges::find_if(offers, &ShipAction::IsAvailable);
        const bool isRich = Stock().food > 20 && Stock().oxygen > 20;
        return isRich && offer != offers.end() ? *offer : actions.back();
    }

    void AutoPlayer::PlanDay()
    {
        const bool isSaving = dynamic_cast<const EmergencyRation*>(&Station().GetRationPolicy()) != nullptr;
        if (IsStarving() && !isSaving)
        {
            m_session.SetRation(std::make_unique<EmergencyRation>());
        }
        else if (!IsStarving() && isSaving)
        {
            m_session.SetRation(std::make_unique<NormalRation>());
        }

        std::vector<Survivor*> alive = Station().GetAlive();
        for (Survivor* const survivor : alive)
        {
            m_session.Assign(*survivor, Rest{});
        }

        std::ranges::stable_sort(alive, {}, GetPlanningOrder);
        for (Survivor* const survivor : alive)
        {
            // Последнее желание — отдых — доступно всегда
            const std::vector<Assignment> wishes = GetWishes(*survivor);
            const auto choice = std::ranges::find_if(wishes, [&](const Assignment& wish) {
                return !Station().WhyCannotAssign(*survivor, wish).has_value();
            });
            m_session.Assign(*survivor, *choice);
        }
    }

    bool AutoPlayer::IsStarving() const
    {
        const int need = Station().CountAlive() * 2;
        return Stock().food < need || Stock().oxygen < need;
    }

    std::vector<Assignment> AutoPlayer::GetWishes(const Survivor& survivor) const
    {
        std::vector<Assignment> wishes{ Treatment{} };

        if (!survivor.IsHealthy() || survivor.GetHealth() < 35)
        {
            wishes.push_back(Rest{});
        }

        // Одного ремонтника за раз хватает, детали берегутся
        const Profession profession = survivor.GetProfession();
        if ((profession == Profession::eEngineer || profession == Profession::eDoctor) && CountDoing<RepairOf>() == 0)
        {
            for (BaseModule* const module : Station().GetRepairQueue())
            {
                if (module->IsDestroyed() || module->GetDurability() < REPAIR_THRESHOLD)
                {
                    wishes.push_back(RepairOf{ module });
                }
            }
        }

        wishes.push_back(GetMostNeeded(survivor));
        wishes.push_back(Rest{});
        return wishes;
    }

    Assignment AutoPlayer::GetMostNeeded(const Survivor& survivor) const
    {
        struct Need
        {
            double urgency{ 0.0 }; // меньше число — острее нужда
            Assignment assignment{};
        };

        const int alive = Station().CountAlive();
        const int planned = CountDoing<GoOutside>();
        const int daysLeft = std::max(1, m_session.GetNextRescueDay() - m_session.GetDay());
        const Profession profession = survivor.GetProfession();

        const bool canForage
            = (profession == Profession::eGuard || profession == Profession::ePilot) && survivor.GetHealth() > 60;
        const Assignment foodJob
            = canForage ? Assignment{ GoOutside{ &GetZone(ZoneId::eCargo) } } : WorkAt<GreenhouseModule>();
        const Assignment energyJob = profession == Profession::ePilot && planned == 0
            ? Assignment{ GoOutside{ &GetZone(ZoneId::eAsteroid) } }
            : WorkAt<ReactorModule>();

        const std::array<Need, 4> needs{ {
            { GetDays(Stock().oxygen + 5 * CountWorkers<LifeSupportModule>(), alive), WorkAt<LifeSupportModule>() },
            { GetDays(Stock().food + 6 * CountWorkers<GreenhouseModule>(), alive), foodJob },
            { GetEnergyUrgency(daysLeft), energyJob },
            { Stock().parts + 4 * planned < 6 ? 2.5 : 9.0, GoOutside{ &GetZone(ZoneId::eDebris) } },
        } };
        return std::ranges::min_element(needs, {}, &Need::urgency)->assignment;
    }

    double AutoPlayer::GetEnergyUrgency(int daysLeft) const
    {
        const int target = m_session.GetDifficulty().rescueEnergy + 5;
        const int planned = Stock().energy + 5 * CountWorkers<ReactorModule>();
        return planned >= target ? 10.0
                                 : LOW_RESERVE_DAYS * (planned + daysLeft) / static_cast<double>(target);
    }

} // namespace space_station
