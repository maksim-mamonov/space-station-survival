#include "persistence/game_storage.hpp"
#include "engine/station_factory.hpp"
#include "station_errors.hpp"
#include <algorithm>
#include <charconv>
#include <format>
#include <fstream>
#include <map>
#include <ranges>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace space_station
{

    namespace
    {
        constexpr int CURRENT_VERSION = 1;
        constexpr char SEPARATOR = '\t';

        using Fields = std::vector<std::string>;

        // Любое число значений через табуляцию
        template <typename... Values>
        void WriteLine(std::string& text, std::string_view key, const Values&... values)
        {
            text += key;
            ((text += std::format("{}{}", SEPARATOR, values)), ...);
            text += '\n';
        }

        // Enum хранится числом
        template <typename Enum>
        int ToNumber(Enum value)
        {
            return static_cast<int>(value);
        }

        template <typename Number>
        Number ParseNumber(const std::string& text)
        {
            Number value{};
            const char* const end = text.data() + text.size();
            const auto [last, error] = std::from_chars(text.data(), end, value);
            if (error != std::errc{} || last != end)
            {
                throw std::invalid_argument{ "ожидалось число, а не «" + text + "»" };
            }
            return value;
        }

        // last — последнее допустимое значение перечисления
        template <typename Enum>
        Enum ParseEnum(const std::string& text, Enum last)
        {
            const int value = ParseNumber<int>(text);
            if (value < 0 || value > ToNumber(last))
            {
                throw std::invalid_argument{ "недопустимое значение " + text };
            }
            return static_cast<Enum>(value);
        }

        Fields Split(const std::string& line)
        {
            Fields fields{};
            std::istringstream stream{ line };
            for (std::string field{}; std::getline(stream, field, SEPARATOR);)
            {
                fields.push_back(field);
            }
            return fields;
        }

        // Строки файла по ключам. Проверяет, что нужная строка есть и в ней достаточно полей.
        class SaveReader
        {
        private:
            std::map<std::string, std::vector<Fields>> m_lines{};

        public:
            explicit SaveReader(const std::string& text)
            {
                std::istringstream stream{ text };
                for (std::string line{}; std::getline(stream, line);)
                {
                    Fields fields = Split(line);
                    if (!fields.empty())
                    {
                        const std::string key = fields.front();
                        fields.erase(fields.begin());
                        m_lines[key].push_back(std::move(fields));
                    }
                }
            }

            [[nodiscard]] std::vector<Fields> GetAll(const std::string& key, std::size_t count) const
            {
                const auto found = m_lines.find(key);
                if (found == m_lines.end())
                {
                    return {};
                }
                for (const Fields& fields : found->second)
                {
                    if (fields.size() != count)
                    {
                        throw std::invalid_argument{ "неверное число полей в строке «" + key + "»" };
                    }
                }
                return found->second;
            }

            [[nodiscard]] Fields Get(const std::string& key, std::size_t count) const
            {
                std::vector<Fields> lines = GetAll(key, count);
                if (lines.size() != 1)
                {
                    throw std::invalid_argument{ "нет строки «" + key + "»" };
                }
                return std::move(lines.front());
            }

            template <typename Number>
            [[nodiscard]] Number GetNumber(const std::string& key) const
            {
                return ParseNumber<Number>(Get(key, 1).front());
            }
        };

        void RestoreModules(const SaveReader& reader, const ModuleList& modules)
        {
            const std::vector<Fields> lines = reader.GetAll("module", 4);
            for (const auto& module : modules)
            {
                const auto saved = std::ranges::find_if(
                    lines, [&](const Fields& fields) { return fields[0] == module->GetSerial(); });
                if (saved == lines.end())
                {
                    throw std::invalid_argument{ "нет отсека " + module->GetSerial() };
                }
                module->RestoreState(ParseNumber<int>((*saved)[1]), ParseNumber<int>((*saved)[2]) != 0,
                    ParseNumber<int>((*saved)[3]) != 0);
            }
        }

        void RestoreWork(const std::vector<Fields>& crewLines, SpaceStation& station)
        {
            for (std::size_t i{ 0 }; i < crewLines.size(); ++i)
            {
                Survivor& survivor = station.GetCrew()[i];
                for (const auto& module : station.GetModules())
                {
                    // Отсек могли разрушить уже после назначения: тогда выживший остаётся без задания
                    const WorkIn work{ module.get() };
                    if (module->GetSerial() == crewLines[i][5] && !station.WhyCannotAssign(survivor, work))
                    {
                        station.Assign(survivor, work);
                    }
                }
            }
        }

        LoadedGame Restore(const std::string& text)
        {
            const SaveReader reader{ text };
            if (const int version = reader.GetNumber<int>("version"); version != CURRENT_VERSION)
            {
                throw StationError{ std::format("неизвестная версия сохранения: {}", version) };
            }

            const std::string difficultyName = reader.Get("difficulty", 1).front();
            const auto difficulty = std::ranges::find(AllDifficulties(), difficultyName, &Difficulty::name);
            if (difficulty == AllDifficulties().end())
            {
                throw StationError{ "неизвестная сложность «" + difficultyName + "»" };
            }

            const Fields stockFields = reader.Get("stock", RESOURCES.size());
            Supplies stock{};
            for (std::size_t i{ 0 }; i < RESOURCES.size(); ++i)
            {
                stock.*RESOURCES[i].value = ParseNumber<int>(stockFields[i]);
            }
            stock.EnsureCovers({}); // отрицательных запасов не бывает

            ModuleList modules = CreateModules();
            RestoreModules(reader, modules);

            const std::vector<Fields> crewLines = reader.GetAll("survivor", 6);
            if (crewLines.empty())
            {
                throw std::invalid_argument{ "нет экипажа" };
            }
            std::vector<Survivor> crew{};
            for (const Fields& fields : crewLines)
            {
                crew.emplace_back(fields[0], ParseEnum(fields[1], Profession::eBotanist), ParseNumber<int>(fields[2]),
                    ParseNumber<int>(fields[3]), ParseEnum(fields[4], Status::eDead));
            }

            SpaceStation station{ reader.Get("station", 1).front(), std::move(modules), std::move(crew), stock };
            if (reader.GetNumber<int>("emergency_ration") != 0)
            {
                station.SetRationPolicy(std::make_unique<EmergencyRation>());
            }
            RestoreWork(crewLines, station);

            std::vector<JournalEntry> entries{};
            for (const Fields& fields : reader.GetAll("journal", 3))
            {
                entries.push_back({ ParseNumber<int>(fields[0]), ParseEnum(fields[1], EntryKind::eDanger), fields[2] });
            }

            LoadedGame game{};
            game.journal = std::make_unique<Journal>();
            game.journal->Restore(std::move(entries));
            game.random = std::make_unique<GameRandom>(reader.GetNumber<std::uint64_t>("random"));
            game.session
                = std::make_unique<GameSession>(std::move(station), *difficulty, *game.random, *game.journal);
            game.session->RestoreProgress(reader.GetNumber<int>("day"), reader.GetNumber<int>("next_rescue_day"));
            return game;
        }

        // Сначала временный файл, затем замена: сбой при записи не испортит прежнее сохранение
        void WriteFile(const std::filesystem::path& path, const std::string& text)
        {
            std::filesystem::path temporary = path;
            temporary += ".tmp";
            {
                std::ofstream file{ temporary, std::ios::binary | std::ios::trunc };
                file << text;
                file.flush();
                if (!file)
                {
                    throw StationError{ "не удалось записать файл " + path.filename().string() };
                }
            }
            std::filesystem::rename(temporary, path);
        }

        std::string ReadFile(const std::filesystem::path& path)
        {
            const std::ifstream file{ path, std::ios::binary };
            if (!file)
            {
                throw StationError{ "не удалось прочитать файл " + path.filename().string() };
            }
            std::ostringstream text{};
            text << file.rdbuf();
            return text.str();
        }
    } // namespace

    std::string SaveToText(const GameSession& session, const GameRandom& random)
    {
        if (session.GetPhase() != Phase::ePlanning)
        {
            throw StationError{ "сохраниться можно, только когда рядом нет корабля" };
        }

        const SpaceStation& station = session.GetStation();
        const Supplies& stock = station.GetStock();
        const bool isEmergency = dynamic_cast<const EmergencyRation*>(&station.GetRationPolicy()) != nullptr;

        std::string text{};
        WriteLine(text, "version", CURRENT_VERSION);
        WriteLine(text, "difficulty", session.GetDifficulty().name);
        WriteLine(text, "station", station.GetName());
        WriteLine(text, "day", session.GetDay());
        WriteLine(text, "next_rescue_day", session.GetNextRescueDay());
        WriteLine(text, "random", random.GetState());
        WriteLine(text, "emergency_ration", isEmergency ? 1 : 0);
        WriteLine(text, "stock", stock.oxygen, stock.food, stock.parts, stock.energy, stock.medicine);

        for (const auto& module : station.GetModules())
        {
            const auto* const system = dynamic_cast<const IActivatable*>(module.get());
            const bool isActive = system != nullptr && system->IsActive();
            WriteLine(text, "module", module->GetSerial(), module->GetDurability(), module->IsDestroyed() ? 1 : 0,
                isActive ? 1 : 0);
        }

        for (const Survivor& survivor : station.GetCrew())
        {
            const auto* const work = std::get_if<WorkIn>(&survivor.GetAssignment());
            WriteLine(text, "survivor", survivor.GetName(), ToNumber(survivor.GetProfession()),
                survivor.GetMaxHealth(), survivor.GetHealth(), ToNumber(survivor.GetStatus()),
                work != nullptr ? work->module->GetSerial() : "-");
        }

        for (const JournalEntry& entry : session.GetJournal().GetEntries())
        {
            WriteLine(text, "journal", entry.day, ToNumber(entry.kind), entry.text);
        }
        return text;
    }

    LoadedGame LoadFromText(const std::string& text)
    {
        try
        {
            return Restore(text);
        }
        catch (const std::invalid_argument& error)
        {
            // Недопустимые значения (например, здоровье больше максимума) — тоже ошибка сохранения
            throw StationError{ std::string{ "сохранение повреждено: " } + error.what() };
        }
    }

    GameStorage::GameStorage(const std::filesystem::path& folder)
        : m_savePath{ folder / "save.txt" }
        , m_recordsPath{ folder / "records.txt" }
    {
        std::filesystem::create_directories(folder);
    }

    bool GameStorage::HasSave() const
    {
        return std::filesystem::exists(m_savePath);
    }

    void GameStorage::Save(const GameSession& session, const GameRandom& random) const
    {
        WriteFile(m_savePath, SaveToText(session, random));
    }

    LoadedGame GameStorage::Load() const
    {
        return LoadFromText(ReadFile(m_savePath));
    }

    void GameStorage::DeleteSave() const
    {
        std::filesystem::remove(m_savePath);
    }

    std::vector<ScoreRecord> GameStorage::LoadRecords() const
    {
        std::vector<ScoreRecord> records{};
        if (!std::filesystem::exists(m_recordsPath))
        {
            return records;
        }

        try
        {
            for (const Fields& fields : SaveReader{ ReadFile(m_recordsPath) }.GetAll("record", 6))
            {
                records.push_back({ fields[0], fields[1], ParseNumber<int>(fields[2]),
                    ParseEnum(fields[3], Outcome::eStationLost), ParseNumber<int>(fields[4]),
                    ParseNumber<int>(fields[5]) });
            }
        }
        catch (const std::invalid_argument& error)
        {
            throw StationError{ std::string{ "таблица рекордов повреждена: " } + error.what() };
        }
        return records;
    }

    void GameStorage::AddRecord(const ScoreRecord& record) const
    {
        std::vector<ScoreRecord> records = LoadRecords();
        records.push_back(record);
        std::ranges::stable_sort(records, std::greater{}, &ScoreRecord::score);

        std::string text{};
        for (const ScoreRecord& item : records | std::views::take(MAX_RECORDS))
        {
            WriteLine(text, "record", item.date, item.difficulty, item.days, ToNumber(item.outcome), item.survivors,
                item.score);
        }
        WriteFile(m_recordsPath, text);
    }

} // namespace space_station
