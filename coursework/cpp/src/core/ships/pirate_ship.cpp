#include "ships/pirate_ship.hpp"
#include "station_errors.hpp"
#include <format>
#include <utility>

namespace space_station
{

    namespace
    {
        constexpr int STOLEN_FOOD = 8;
        constexpr int BRIBE_FOOD = 6;
    }

    PirateShip::PirateShip(std::string callSign, int strength, const GameContext& context)
        : Ship{ std::move(callSign), context }
        , m_strength{ strength }
    {
    }

    std::string PirateShip::GetGreeting() const
    {
        return std::format("Отдавайте провизию, или откроем огонь! (сила атаки {})", m_strength);
    }

    std::vector<ShipAction> PirateShip::GetActions()
    {
        const Supplies bribe{ .food = BRIBE_FOOD };
        std::optional<std::string> noFood{};
        if (!Station().GetStock().Covers(bribe))
        {
            noFood = "не хватает провизии";
        }

        return {
            { std::format("Поднять щит ({} энергии, выдержит {})",
                  Station().Find<DefenseModule>().GetActivationCost(), GetShieldPower()),
                [this] { Defend(); }, std::nullopt },
            { std::format("Откупиться ({})", bribe.ToString()), [this, bribe] { PayBribe(bribe); }, noFood },
            { "Не сопротивляться", [this] { Attack(0); }, std::nullopt },
        };
    }

    int PirateShip::GetShieldPower() const
    {
        return DefenseModule::SHIELD_STRENGTH
            + (Station().HasSkilled(Profession::eGuard) ? DefenseModule::GUARD_BONUS : 0);
    }

    void PirateShip::Defend()
    {
        try
        {
            Station().Find<DefenseModule>().Activate(Station());
        }
        catch (const StationError& error)
        {
            Log().Danger(std::format("Защита не сработала: {}.", error.what()));
            Attack(0);
            return;
        }

        const int power = GetShieldPower();
        if (power >= m_strength)
        {
            Log().Good(std::format("Щит выдержал атаку «{}», пираты отступили.", GetCallSign()));
            Leave();
            return;
        }

        Attack(power);
    }

    void PirateShip::PayBribe(const Supplies& bribe)
    {
        Station().Spend(bribe);
        Log().Warning(std::format("«{}» получил откуп: {}, и улетел.", GetCallSign(), bribe.ToString()));
        Leave();
    }

    void PirateShip::Attack(int absorbed)
    {
        const std::vector<BaseModule*> targets = Station().GetIntactModules();
        const int damage = m_strength - absorbed;
        if (!targets.empty())
        {
            BaseModule& target = *Random().Pick(targets);
            target.TakeDamage(damage);
            Log().Danger(std::format("«{}» обстрелял отсек «{}»: −{}% прочности.", GetCallSign(), target.GetName(), damage));
            if (target.IsDestroyed())
            {
                Log().Danger(std::format("Отсек «{}» разрушен.", target.GetName()));
            }
        }

        if (absorbed == 0)
        {
            const Supplies stolen = Station().TakeUpTo({ .food = STOLEN_FOOD });
            Log().Danger(stolen.IsEmpty() ? "Красть пиратам было нечего."
                                          : std::format("Украдено: {}.", stolen.ToString()));
        }

        Leave();
    }

} // namespace space_station
