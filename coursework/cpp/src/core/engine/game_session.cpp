#include "engine/game_session.hpp"
#include "crew/expedition.hpp"
#include "engine/station_factory.hpp"
#include "ships/pirate_ship.hpp"
#include "ships/rescue_shuttle.hpp"
#include "ships/trader_ship.hpp"
#include "station_errors.hpp"
#include <algorithm>
#include <array>
#include <format>
#include <numeric>
#include <utility>

namespace space_station
{

    namespace
    {
        constexpr int OXYGEN_SHORTAGE_DAMAGE = 30;
        constexpr int FOOD_SHORTAGE_DAMAGE = 15;
        constexpr int UNTREATED_WOUND_DAMAGE = 10;
        constexpr int REST_HEALING = 6;
        constexpr int MIN_WEAR = 1;
        constexpr int MAX_WEAR = 5;
        constexpr int SHIP_CHANCE = 38;
        constexpr int PIRATE_SHARE = 50;
        constexpr int FIRST_SHIP_DAY = 3;
        constexpr int PIRATE_GROWTH_DAYS = 2;
        constexpr int POINTS_PER_DAY = 10;
        constexpr int POINTS_PER_SURVIVOR = 200;
        constexpr int SPEED_BONUS_DAYS = 30;

        const std::array<std::string, 3> PIRATE_NAMES{ "Чёрная комета", "Ржавый клык", "Пустотный волк" };
        const std::array<std::string, 3> TRADER_NAMES{ "Меркурий", "Старый Боб", "Караван-7" };

        const GameEvent& PickByWeight(const std::vector<const GameEvent*>& candidates, IRandomSource& random)
        {
            const int total = std::accumulate(candidates.begin(), candidates.end(), 0,
                [](int sum, const GameEvent* event) { return sum + event->GetWeight(); });
            int roll = random.Next(1, total);
            for (const GameEvent* const candidate : candidates)
            {
                roll -= candidate->GetWeight();
                if (roll <= 0)
                {
                    return *candidate;
                }
            }
            return *candidates.back();
        }
    } // namespace

    GameSession::GameSession(
        SpaceStation station, const Difficulty& difficulty, IRandomSource& random, Journal& journal)
        : m_station{ std::move(station) }
        , m_difficulty{ difficulty }
        , m_context{ m_station, random, journal }
        , m_nextRescueDay{ difficulty.rescueDay }
    {
    }

    std::unique_ptr<GameSession> GameSession::Start(
        const Difficulty& difficulty, IRandomSource& random, Journal& journal)
    {
        auto session = std::make_unique<GameSession>(CreateStation(difficulty), difficulty, random, journal);
        journal.SetCurrentDay(1);
        journal.Info(std::format("Станция «{}» пережила аварию. Спасательный челнок обещают на сутки {}, "
                                 "для стыковки понадобится {} энергии.",
            session->m_station.GetName(), difficulty.rescueDay, difficulty.rescueEnergy));
        session->m_day = 1; // первые сутки — без происшествий, чтобы игрок осмотрелся
        return session;
    }

    int GameSession::GetScore() const
    {
        if (m_outcome != Outcome::eEvacuated)
        {
            return m_day * POINTS_PER_DAY;
        }

        const int speedBonus = std::max(0, SPEED_BONUS_DAYS - m_day) * POINTS_PER_DAY;
        return m_station.CountAlive() * POINTS_PER_SURVIVOR + speedBonus + m_station.GetStock().Total();
    }

    std::vector<AssignmentOption> GameSession::GetAssignments(const Survivor& survivor) const
    {
        std::vector<Assignment> options{ Rest{}, Treatment{} };
        for (const auto& module : m_station.GetModules())
        {
            if (module->AcceptsWorkers())
            {
                options.push_back(WorkIn{ module.get() });
            }
        }
        for (BaseModule* const module : m_station.GetRepairQueue())
        {
            if (module->GetDurability() < BaseModule::MAX_DURABILITY)
            {
                options.push_back(RepairOf{ module });
            }
        }
        for (const Zone& zone : AllZones())
        {
            options.push_back(GoOutside{ &zone });
        }

        std::vector<AssignmentOption> result{};
        for (const Assignment& option : options)
        {
            result.push_back({ option, m_station.WhyCannotAssign(survivor, option) });
        }
        return result;
    }

    void GameSession::Assign(Survivor& survivor, const Assignment& assignment)
    {
        EnsurePhase(Phase::ePlanning);
        m_station.Assign(survivor, assignment);
    }

    void GameSession::SetRation(std::unique_ptr<IRationPolicy> policy)
    {
        EnsurePhase(Phase::ePlanning);
        m_station.SetRationPolicy(std::move(policy));
        Log().Info(std::format("Правило пайка: {}.", m_station.GetRationPolicy().GetName()));
    }

    void GameSession::ToggleLifeSupport()
    {
        EnsurePhase(Phase::ePlanning);
        auto& lifeSupport = m_station.Find<LifeSupportModule>();
        if (lifeSupport.IsActive())
        {
            lifeSupport.Deactivate();
        }
        else
        {
            lifeSupport.Activate(m_station);
        }
    }

    void GameSession::ChooseShipAction(const ShipAction& action)
    {
        EnsurePhase(Phase::eShipVisit);
        m_ship->Execute(action);
        if (m_ship->HasLeft())
        {
            m_ship.reset();
            m_phase = Phase::ePlanning;
        }

        CheckOutcome();
    }

    void GameSession::EndDay()
    {
        EnsurePhase(Phase::ePlanning);

        RunExpeditions();
        RunModules();
        RunRepairs();
        RunTreatment();
        RunRest();
        RunWear();
        PrepareNextDay();

        CheckOutcome();
        if (m_phase != Phase::eFinished)
        {
            StartDay();
        }
    }

    void GameSession::RestoreProgress(int day, int nextRescueDay)
    {
        m_day = day;
        m_nextRescueDay = nextRescueDay;
        Log().SetCurrentDay(day);
    }

    void GameSession::StartDay()
    {
        ++m_day;
        Log().SetCurrentDay(m_day);
        ConsumeRation();
        RollEvent();
        CheckOutcome();
        if (m_phase != Phase::eFinished)
        {
            MeetShip();
        }
    }

    void GameSession::ConsumeRation()
    {
        const Supplies need = m_station.GetDailyUsage();
        const Supplies taken = m_station.TakeUpTo(need);
        Log().Info(std::format("Паёк экипажа: {}.", taken.ToString()));

        int damage = m_station.GetRationPolicy().GetHealthPenalty();
        if (taken.oxygen < need.oxygen)
        {
            damage += OXYGEN_SHORTAGE_DAMAGE;
            Log().Danger("Кислорода не хватает на всех!");
        }

        if (taken.food < need.food)
        {
            damage += FOOD_SHORTAGE_DAMAGE;
            Log().Danger("Провизии не хватает на всех!");
        }

        if (damage > 0)
        {
            HurtEveryone(damage, "гибель от лишений");
        }
    }

    void GameSession::RollEvent()
    {
        const int roll = Random().Next(1, 100);
        const bool isBad = roll <= m_difficulty.badEventChance;
        if (!isBad && roll > m_difficulty.badEventChance + m_difficulty.goodEventChance)
        {
            return; // ничего не случилось
        }

        std::vector<const GameEvent*> candidates{};
        for (const auto& event : AllEvents())
        {
            if (event->IsBad() == isBad && event->CanHappen(m_station))
            {
                candidates.push_back(event.get());
            }
        }

        if (!candidates.empty())
        {
            PickByWeight(candidates, Random()).Apply(m_context);
        }
    }

    void GameSession::MeetShip()
    {
        if (m_day >= m_nextRescueDay)
        {
            m_nextRescueDay = m_day + Random().Next(2, 4); // если откажутся, челнок вернётся
            m_ship = std::make_unique<RescueShuttle>("Надежда", m_difficulty.rescueEnergy, m_context);
        }
        else if (m_day >= FIRST_SHIP_DAY && Random().Chance(SHIP_CHANCE))
        {
            // Значения получены заранее: порядок вычисления аргументов функции в C++ не определён
            if (Random().Chance(PIRATE_SHARE))
            {
                const std::string name = Random().Pick(PIRATE_NAMES);
                const int strength
                    = m_difficulty.pirateStrength + m_day / PIRATE_GROWTH_DAYS + Random().Next(-5, 5);
                m_ship = std::make_unique<PirateShip>(name, strength, m_context);
            }
            else
            {
                const std::string name = Random().Pick(TRADER_NAMES);
                m_ship = std::make_unique<TraderShip>(name, TraderShip::RollOffers(Random()), m_context);
            }
        }

        if (m_ship)
        {
            m_phase = Phase::eShipVisit;
            Log().Warning(std::format("На радаре {} «{}».", m_ship->GetKind(), m_ship->GetCallSign()));
        }
    }

    void GameSession::RunExpeditions()
    {
        for (Survivor* const survivor : m_station.GetAlive())
        {
            if (const auto* const task = std::get_if<GoOutside>(&survivor->GetAssignment()))
            {
                Expedition expedition{ *survivor, *task->zone };
                m_station.Receive(expedition.Run(Random(), Log()));
            }
        }
    }

    void GameSession::RunModules()
    {
        for (const auto& module : m_station.GetModules())
        {
            if (!module->IsRunning())
            {
                continue;
            }

            const Supplies energy{ .energy = module->GetEnergyUsage() };
            if (!m_station.GetStock().Covers(energy))
            {
                Log().Danger(std::format("Отсек «{}» обесточен и сегодня не работал.", module->GetName()));
                continue;
            }

            m_station.Spend(energy);
            const Supplies output = module->DailyOutput(m_station.WorkersOf(*module));
            if (!output.IsEmpty())
            {
                m_station.Receive(output);
                Log().Info(std::format("{}, выработка: {}.", module->GetName(), output.ToString()));
            }
        }
    }

    void GameSession::RunRepairs()
    {
        for (const Survivor* const worker : m_station.GetAlive())
        {
            // Отсек мог починить кто-то до него — тогда детали не тратятся
            const auto* const task = std::get_if<RepairOf>(&worker->GetAssignment());
            if (task == nullptr || !worker->IsHealthy() || task->module->GetDurability() == BaseModule::MAX_DURABILITY)
            {
                continue;
            }

            BaseModule& module = *task->module;
            m_station.Spend(SpaceStation::CostOf(*task));
            module.Repair(*worker);
            Log().Good(std::format("{} чинит отсек «{}»: прочность {}%{}", worker->GetName(), module.GetName(),
                module.GetDurability(), module.IsDestroyed() ? ", заработает после полного восстановления." : "."));
        }
    }

    void GameSession::RunTreatment()
    {
        // Врач лечит других: себе самому навык не помогает, ведь раненый он не IsHealthy
        const bool hasDoctor = m_station.HasSkilled(Profession::eDoctor);
        for (Survivor* const patient : m_station.GetAlive())
        {
            if (patient->IsDoing<Treatment>())
            {
                m_station.Spend(MedicalModule::TREATMENT_COST);
                m_station.Find<MedicalModule>().Treat(*patient, hasDoctor);
                Log().Good(std::format("{}: лечение окончено, здоровье {}.", patient->GetName(), patient->GetHealth()));
            }
        }
    }

    void GameSession::RunRest()
    {
        for (Survivor* const survivor : m_station.GetAlive())
        {
            if (!survivor->IsHealthy())
            {
                survivor->LoseHealth(UNTREATED_WOUND_DAMAGE);
                Log().Warning(survivor->IsAlive()
                        ? std::format("{}: рана не залечена, здоровье {}.", survivor->GetName(), survivor->GetHealth())
                        : std::format("{}: смерть от ран.", survivor->GetName()));
            }
            else if (survivor->IsDoing<Rest>())
            {
                survivor->Heal(REST_HEALING);
            }
        }
    }

    void GameSession::RunWear()
    {
        for (BaseModule* const module : m_station.GetIntactModules())
        {
            module->TakeDamage(Random().Next(MIN_WEAR, MAX_WEAR));
            if (module->IsDestroyed())
            {
                Log().Danger(std::format("Отсек «{}» разрушился от износа.", module->GetName()));
            }
        }

        m_station.Receive({}); // если склад разрушен, лишнее пропадает
    }

    void GameSession::PrepareNextDay()
    {
        m_station.Find<DefenseModule>().Deactivate();
        m_station.ResetDailyAssignments();
    }

    void GameSession::HurtEveryone(int damage, std::string_view deathReason)
    {
        for (Survivor* const survivor : m_station.GetAlive())
        {
            survivor->LoseHealth(damage);
            if (!survivor->IsAlive())
            {
                Log().Danger(std::format("{}: {}.", survivor->GetName(), deathReason));
            }
        }
    }

    void GameSession::CheckOutcome()
    {
        if (m_station.IsEvacuated())
        {
            m_outcome = Outcome::eEvacuated;
        }
        else if (m_station.CountAlive() == 0)
        {
            m_outcome = Outcome::eCrewDead;
        }
        else if (m_station.IsLost())
        {
            m_outcome = Outcome::eStationLost;
        }

        if (m_outcome != Outcome::eInProgress)
        {
            m_phase = Phase::eFinished;
            m_ship.reset();
        }
    }

    void GameSession::EnsurePhase(Phase expected) const
    {
        if (m_phase == expected)
        {
            return;
        }

        switch (m_phase)
        {
        case Phase::eShipVisit:
            throw StationError{ "сначала ответьте кораблю" };
        case Phase::eFinished:
            throw StationError{ "партия окончена" };
        case Phase::ePlanning:
            throw StationError{ "у станции нет корабля" };
        }
    }

} // namespace space_station
