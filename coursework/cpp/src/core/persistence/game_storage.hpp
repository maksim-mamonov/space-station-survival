#pragma once

#include "engine/game_session.hpp"
#include "game_random.hpp"
#include "journal.hpp"
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace space_station
{

    // Загруженная партия вместе с тем, на что она ссылается.
    // Порядок полей важен: партия уничтожается первой.
    struct LoadedGame
    {
        std::unique_ptr<Journal> journal{};
        std::unique_ptr<GameRandom> random{};
        std::unique_ptr<GameSession> session{};
    };

    // Партия ↔ текст. Строка файла — ключ и значения через табуляцию.
    // StationError, если сохранить сейчас нельзя или текст повреждён.
    [[nodiscard]] std::string SaveToText(const GameSession& session, const GameRandom& random);
    [[nodiscard]] LoadedGame LoadFromText(const std::string& text);

    struct ScoreRecord
    {
        std::string date{};
        std::string difficulty{};
        int days{ 0 };
        Outcome outcome{ Outcome::eInProgress };
        int survivors{ 0 };
        int score{ 0 };
    };

    // Хранит сохранение и таблицу рекордов в файлах
    class GameStorage
    {
    private:
        std::filesystem::path m_savePath{};
        std::filesystem::path m_recordsPath{};

    public:
        static constexpr std::size_t MAX_RECORDS = 10;

        explicit GameStorage(const std::filesystem::path& folder);

        [[nodiscard]] bool HasSave() const;
        void Save(const GameSession& session, const GameRandom& random) const;

        // Повреждённый файл — StationError для игрока, а не аварийное завершение
        [[nodiscard]] LoadedGame Load() const;
        void DeleteSave() const;

        [[nodiscard]] std::vector<ScoreRecord> LoadRecords() const;
        void AddRecord(const ScoreRecord& record) const;
    };

} // namespace space_station
