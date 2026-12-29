#pragma once

#include "engine/difficulty.hpp"
#include "events/game_events.hpp"
#include "ships/ship.hpp"
#include <memory>
#include <string_view>
#include <vector>

namespace space_station
{

    enum class Phase
    {
        eShipVisit, // у станции корабль, ждём решения игрока
        ePlanning,  // игрок распределяет экипаж
        eFinished,  // партия окончена
    };

    enum class Outcome
    {
        eInProgress,
        eEvacuated,
        eCrewDead,
        eStationLost,
    };

    // Задание, которое можно предложить выжившему, и причина запрета
    struct AssignmentOption
    {
        Assignment assignment{};
        std::optional<std::string> blockReason{};
    };

    // Партия: ведёт суточный цикл и следит за концом игры.
    // Ничего не знает о консоли: игрок действует через методы, а узнаёт новости из журнала.
    // Генератор и журнал принадлежат вызывающему коду и должны жить дольше партии.
    class GameSession
    {
    private:
        SpaceStation m_station;
        Difficulty m_difficulty;
        GameContext m_context;
        int m_day{ 0 };
        int m_nextRescueDay{ 0 };
        Phase m_phase{ Phase::ePlanning };
        Outcome m_outcome{ Outcome::eInProgress };
        std::unique_ptr<Ship> m_ship{};

    public:
        GameSession(SpaceStation station, const Difficulty& difficulty, IRandomSource& random, Journal& journal);

        // Корабль и контекст ссылаются на m_station, поэтому партия не копируется и не перемещается
        GameSession(const GameSession&) = delete;
        GameSession& operator=(const GameSession&) = delete;

        [[nodiscard]] static std::unique_ptr<GameSession> Start(
            const Difficulty& difficulty, IRandomSource& random, Journal& journal);

        [[nodiscard]] SpaceStation& GetStation()
        {
            return m_station;
        }

        [[nodiscard]] const SpaceStation& GetStation() const
        {
            return m_station;
        }

        [[nodiscard]] const Difficulty& GetDifficulty() const
        {
            return m_difficulty;
        }

        [[nodiscard]] const Journal& GetJournal() const
        {
            return m_context.journal;
        }

        [[nodiscard]] int GetDay() const
        {
            return m_day;
        }

        // Сутки, в которые прилетит спасательный челнок
        [[nodiscard]] int GetNextRescueDay() const
        {
            return m_nextRescueDay;
        }

        [[nodiscard]] Phase GetPhase() const
        {
            return m_phase;
        }

        [[nodiscard]] Outcome GetOutcome() const
        {
            return m_outcome;
        }

        // Корабль у станции или nullptr
        [[nodiscard]] Ship* GetShip() const
        {
            return m_ship.get();
        }

        // Победа: выжившие важнее всего, затем быстрота и остаток припасов.
        // Поражение: сколько суток удалось продержаться.
        [[nodiscard]] int GetScore() const;

        [[nodiscard]] std::vector<AssignmentOption> GetAssignments(const Survivor& survivor) const;

        // Действия игрока. StationError, если правила их не разрешают.
        void Assign(Survivor& survivor, const Assignment& assignment);
        void SetRation(std::unique_ptr<IRationPolicy> policy);
        void ToggleLifeSupport();
        void ChooseShipAction(const ShipAction& action);

        // Завершить сутки и, если партия не окончена, начать следующие
        void EndDay();

        // Восстановление из сохранения: партия всегда сохраняется в фазе планирования
        void RestoreProgress(int day, int nextRescueDay);

    private:
        void StartDay();
        void ConsumeRation();
        void RollEvent();
        void MeetShip();

        void RunExpeditions();
        void RunModules();
        void RunRepairs();
        void RunTreatment();
        void RunRest();
        void RunWear();
        void PrepareNextDay();

        void HurtEveryone(int damage, std::string_view deathReason);
        void CheckOutcome();
        void EnsurePhase(Phase expected) const;

        [[nodiscard]] Journal& Log() const
        {
            return m_context.journal;
        }

        [[nodiscard]] IRandomSource& Random() const
        {
            return m_context.random;
        }
    };

} // namespace space_station
