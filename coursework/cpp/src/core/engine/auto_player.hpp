#pragma once

#include "engine/game_session.hpp"

namespace space_station
{

    // Компьютерный игрок для показательной партии и проверки баланса.
    // Пользуется только открытыми методами GameSession — теми же, что и человек.
    class AutoPlayer
    {
    private:
        GameSession& m_session;

    public:
        explicit AutoPlayer(GameSession& session)
            : m_session{ session }
        {
        }

        [[nodiscard]] ShipAction ChooseShipAction() const;

        // Раздать задания на сутки: сначала лечение и срочный ремонт, затем самое дефицитное
        void PlanDay();

    private:
        [[nodiscard]] bool IsStarving() const;
        [[nodiscard]] std::vector<Assignment> GetWishes(const Survivor& survivor) const;
        [[nodiscard]] Assignment GetMostNeeded(const Survivor& survivor) const;
        [[nodiscard]] double GetEnergyUrgency(int daysLeft) const;

        [[nodiscard]] SpaceStation& Station() const
        {
            return m_session.GetStation();
        }

        [[nodiscard]] const Supplies& Stock() const
        {
            return Station().GetStock();
        }

        template <typename Module>
        [[nodiscard]] int CountWorkers() const
        {
            return static_cast<int>(Station().WorkersOf(Station().Find<Module>()).size());
        }

        template <typename Module>
        [[nodiscard]] Assignment WorkAt() const
        {
            return WorkIn{ &Station().Find<Module>() };
        }

        // Сколько живых заняты заданием вида Task
        template <typename Task>
        [[nodiscard]] int CountDoing() const;
    };

} // namespace space_station
