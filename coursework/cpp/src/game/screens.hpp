#pragma once

#include "engine/game_session.hpp"
#include "persistence/game_storage.hpp"
#include "terminal.hpp"
#include <cstddef>
#include <vector>

namespace space_station
{

    // Экраны игры: только показывают состояние, ничего не меняют
    class Screens
    {
    private:
        const Terminal& m_terminal;

    public:
        explicit Screens(const Terminal& terminal)
            : m_terminal{ terminal }
        {
        }

        void Dashboard(GameSession& session) const;
        void News(const GameSession& session, std::size_t fromEntry) const;
        void FullJournal(const GameSession& session) const;
        void ShipVisit(const Ship& ship) const;
        void Finish(GameSession& session) const;
        void Records(const std::vector<ScoreRecord>& records) const;
        void Help() const;

    private:
        void PrintEntry(const JournalEntry& entry) const;
        void PrintStock(const GameSession& session) const;
        void PrintResource(std::string_view name, int amount, int capacity, std::string_view note) const;
        void PrintModules(const SpaceStation& station) const;
        void PrintCrew(const SpaceStation& station) const;
    };

} // namespace space_station
