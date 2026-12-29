#pragma once

#include "game_random.hpp"
#include "journal.hpp"
#include "space_station.hpp"
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace space_station
{

    // Всё, на что корабль или событие может повлиять
    struct GameContext
    {
        SpaceStation& station;
        IRandomSource& random;
        Journal& journal;
    };

    // Действие игрока при встрече с кораблём. Что именно произойдёт, задаёт лямбда
    // (делегирование), поэтому интерфейсу не нужно знать виды кораблей.
    struct ShipAction
    {
        std::string title{};
        std::function<void()> execute{};
        std::optional<std::string> blockReason{}; // почему недоступно; std::nullopt — доступно

        [[nodiscard]] bool IsAvailable() const
        {
            return !blockReason.has_value();
        }
    };

    // Корабль у станции. Каждый вид сам предлагает игроку свои действия.
    class Ship
    {
    private:
        std::string m_callSign{};
        GameContext m_context;
        bool m_hasLeft{ false };

    public:
        virtual ~Ship() = default;

        // Лямбды действий хранят this, поэтому корабль не копируется
        Ship(const Ship&) = delete;
        Ship& operator=(const Ship&) = delete;

        [[nodiscard]] virtual std::string GetKind() const = 0;
        [[nodiscard]] virtual std::string GetGreeting() const = 0;
        [[nodiscard]] virtual std::vector<ShipAction> GetActions() = 0;

        // StationError, если действие недоступно или корабль уже улетел
        void Execute(const ShipAction& action);

        [[nodiscard]] const std::string& GetCallSign() const
        {
            return m_callSign;
        }

        // Визит окончен, корабль улетел
        [[nodiscard]] bool HasLeft() const
        {
            return m_hasLeft;
        }

    protected:
        Ship(std::string callSign, const GameContext& context);

        [[nodiscard]] SpaceStation& Station() const
        {
            return m_context.station;
        }

        [[nodiscard]] IRandomSource& Random() const
        {
            return m_context.random;
        }

        [[nodiscard]] Journal& Log() const
        {
            return m_context.journal;
        }

        void Leave()
        {
            m_hasLeft = true;
        }
    };

} // namespace space_station
