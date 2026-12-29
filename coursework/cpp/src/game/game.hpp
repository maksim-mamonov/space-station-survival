#pragma once

#include "engine/game_session.hpp"
#include "game_random.hpp"
#include "persistence/game_storage.hpp"
#include "screens.hpp"
#include "terminal.hpp"
#include <cstdint>
#include <functional>

namespace space_station
{

    // Меню и ход партии: переводит выбор игрока в вызовы GameSession
    class Game
    {
    private:
        const Terminal& m_terminal;
        Screens m_screens;
        GameStorage m_storage;

        // Есть ли в файле сохранение текущей партии: чужое не удаляем, когда заканчивается другая
        bool m_isCurrentSaved{ false };

    public:
        Game(const Terminal& terminal, GameStorage storage);

        void ShowMainMenu();

        // Партию ведёт AutoPlayer, на экране — то же, что видит человек
        void PlayDemo(std::uint64_t seed) const;

    private:
        void StartNew();
        void Continue();
        void Play(GameSession& session, const GameRandom& random);
        void SaveResult(const GameSession& session) const;
        void MeetShip(GameSession& session, std::size_t newsFrom) const;

        // false — игрок вышел в главное меню
        [[nodiscard]] bool PlanDay(GameSession& session, const GameRandom& random, std::size_t& newsFrom);
        [[nodiscard]] bool ConfirmExit(const GameSession& session, const GameRandom& random);
        void GiveAssignment(GameSession& session) const;
        void Save(const GameSession& session, const GameRandom& random);

        // Нарушение правил и ошибки файлов показываем игроку и продолжаем игру
        bool TryRun(const std::function<void()>& action) const;
    };

} // namespace space_station
