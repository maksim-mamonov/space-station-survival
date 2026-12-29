#include "game.hpp"
#include "engine/auto_player.hpp"
#include "platform.hpp"
#include "station_errors.hpp"
#include "texts.hpp"
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <format>
#include <random>
#include <thread>
#include <utility>

namespace space_station
{

    namespace
    {
        constexpr std::chrono::milliseconds DEMO_DELAY{ 700 };

        std::uint64_t GetNewSeed()
        {
            std::random_device device{};
            return (static_cast<std::uint64_t>(device()) << 32U) | device();
        }

        // С какой записи журнала начинаются новости текущих суток
        std::size_t FindFirstEntryOfDay(const GameSession& session)
        {
            const auto& entries = session.GetJournal().GetEntries();
            const auto first = std::ranges::find_if(
                entries, [&](const JournalEntry& entry) { return entry.day >= session.GetDay(); });
            return static_cast<std::size_t>(first - entries.begin());
        }

        bool IsNormalRation(const SpaceStation& station)
        {
            return dynamic_cast<const NormalRation*>(&station.GetRationPolicy()) != nullptr;
        }
    } // namespace

    Game::Game(const Terminal& terminal, GameStorage storage)
        : m_terminal{ terminal }
        , m_screens{ terminal }
        , m_storage{ std::move(storage) }
    {
    }

    void Game::ShowMainMenu()
    {
        while (true)
        {
            m_terminal.Clear();
            m_terminal.Title("SPACE STATION SURVIVAL");
            m_terminal.Line("\n  Авария на станции «Рассвет». Экипаж ждёт спасателей.\n");
            m_terminal.MenuItem(1, "Новая партия");
            m_terminal.MenuItem(
                2, "Продолжить", m_storage.HasSave() ? std::nullopt : std::optional<std::string>{ "нет сохранения" });
            m_terminal.MenuItem(3, "Как играть");
            m_terminal.MenuItem(4, "Лучшие партии");
            m_terminal.MenuItem(5, "Показательная партия (играет компьютер)");
            m_terminal.MenuItem(0, "Выход");

            switch (m_terminal.ReadNumber(0, 5))
            {
            case 0:
                return;
            case 1:
                StartNew();
                break;
            case 2:
                TryRun([this] { Continue(); });
                break;
            case 3:
                m_screens.Help();
                m_terminal.Pause();
                break;
            case 4:
                TryRun([this] { m_screens.Records(m_storage.LoadRecords()); });
                m_terminal.Pause();
                break;
            case 5:
                PlayDemo(GetNewSeed());
                m_terminal.Pause();
                break;
            default:
                break;
            }
        }
    }

    void Game::PlayDemo(std::uint64_t seed) const
    {
        GameRandom random{ seed };
        Journal journal{};
        const auto session = GameSession::Start(AllDifficulties()[1], random, journal);
        AutoPlayer player{ *session };
        std::size_t shown{ 0 };

        while (session->GetPhase() != Phase::eFinished)
        {
            if (session->GetPhase() == Phase::eShipVisit)
            {
                const ShipAction action = player.ChooseShipAction();
                m_screens.News(*session, shown);
                shown = journal.GetEntries().size();
                m_screens.ShipVisit(*session->GetShip());
                m_terminal.Line(std::format("  Решение: {}", action.title), Color::eCyan);
                session->ChooseShipAction(action);
                continue;
            }

            player.PlanDay();
            m_terminal.Line();
            m_screens.Dashboard(*session);
            m_screens.News(*session, shown);
            shown = journal.GetEntries().size();
            if (m_terminal.IsInteractive())
            {
                std::this_thread::sleep_for(DEMO_DELAY);
            }

            session->EndDay();
        }

        m_screens.News(*session, shown);
        m_screens.Finish(*session);
    }

    void Game::StartNew()
    {
        m_terminal.Clear();
        m_terminal.Title("НОВАЯ ПАРТИЯ");
        m_terminal.Section("Сложность");
        const auto& difficulties = AllDifficulties();
        int number{ 0 };
        for (const Difficulty& item : difficulties)
        {
            m_terminal.MenuItem(++number, std::format("{} запас: {}; челнок на сутки {}, {} энергии",
                PadRight(item.name, 9), item.startStock.ToString(), item.rescueDay, item.rescueEnergy));
        }

        m_terminal.MenuItem(0, "Назад");
        const int choice = m_terminal.ReadNumber(0, static_cast<int>(difficulties.size()));
        if (choice > 0)
        {
            GameRandom random{ GetNewSeed() };
            Journal journal{};
            const auto session
                = GameSession::Start(difficulties[static_cast<std::size_t>(choice) - 1], random, journal);
            m_isCurrentSaved = false;
            Play(*session, random);
        }
    }

    void Game::Continue()
    {
        if (!m_storage.HasSave())
        {
            throw StationError{ "сохранённой партии нет" };
        }

        const LoadedGame game = m_storage.Load();
        m_isCurrentSaved = true;
        Play(*game.session, *game.random);
    }

    void Game::Play(GameSession& session, const GameRandom& random)
    {
        std::size_t newsFrom = FindFirstEntryOfDay(session);
        while (session.GetPhase() != Phase::eFinished)
        {
            if (session.GetPhase() == Phase::eShipVisit)
            {
                MeetShip(session, newsFrom);
                continue;
            }

            m_terminal.Clear();
            m_screens.Dashboard(session);
            m_screens.News(session, newsFrom);
            if (!PlanDay(session, random, newsFrom))
            {
                return;
            }
        }

        m_terminal.Clear();
        m_screens.News(session, newsFrom);
        m_screens.Finish(session);
        TryRun([&] { SaveResult(session); });
        m_terminal.Pause();
    }

    void Game::SaveResult(const GameSession& session) const
    {
        if (m_isCurrentSaved)
        {
            m_storage.DeleteSave(); // законченную партию продолжить нельзя
        }

        const bool isWin = session.GetOutcome() == Outcome::eEvacuated;
        m_storage.AddRecord({ GetCurrentDateText(), session.GetDifficulty().name, session.GetDay(),
            session.GetOutcome(), isWin ? session.GetStation().CountAlive() : 0, session.GetScore() });
    }

    void Game::MeetShip(GameSession& session, std::size_t newsFrom) const
    {
        m_terminal.Clear();
        m_screens.Dashboard(session);
        m_screens.News(session, newsFrom);
        m_screens.ShipVisit(*session.GetShip());

        const std::vector<ShipAction> actions = session.GetShip()->GetActions();
        int number{ 0 };
        for (const ShipAction& action : actions)
        {
            m_terminal.MenuItem(++number, action.title, action.blockReason);
        }

        const int choice = m_terminal.ReadNumber(1, static_cast<int>(actions.size()));
        TryRun([&] { session.ChooseShipAction(actions[static_cast<std::size_t>(choice) - 1]); });
    }

    bool Game::PlanDay(GameSession& session, const GameRandom& random, std::size_t& newsFrom)
    {
        const SpaceStation& station = session.GetStation();
        const auto idle = std::ranges::count_if(station.GetCrew(),
            [](const Survivor& survivor) { return survivor.IsAlive() && survivor.IsDoing<Rest>(); });

        m_terminal.Section("Приказы");
        m_terminal.MenuItem(1, "Дать задание" + (idle > 0 ? std::format(" (отдыхают: {})", idle) : std::string{}));
        m_terminal.MenuItem(2, IsNormalRation(station)
                ? "Перейти на режим экономии (паёк вдвое меньше, здоровье падает)"
                : "Вернуть обычный паёк");
        m_terminal.MenuItem(3, station.Find<LifeSupportModule>().IsActive()
                ? "Выключить жизнеобеспечение (сберечь энергию)"
                : "Включить жизнеобеспечение");
        m_terminal.MenuItem(4, "Журнал за неделю");
        m_terminal.MenuItem(5, "Сохранить партию");
        m_terminal.MenuItem(6, "Как играть");
        m_terminal.MenuItem(9, "Завершить сутки");
        m_terminal.MenuItem(0, "В главное меню");

        switch (m_terminal.ReadNumber(0, 9))
        {
        case 0:
            return !ConfirmExit(session, random);
        case 1:
            GiveAssignment(session);
            break;
        case 2:
            TryRun([&] {
                if (IsNormalRation(station))
                {
                    session.SetRation(std::make_unique<EmergencyRation>());
                }
                else
                {
                    session.SetRation(std::make_unique<NormalRation>());
                }
            });
            break;
        case 3:
            TryRun([&] { session.ToggleLifeSupport(); });
            break;
        case 4:
            m_screens.FullJournal(session);
            m_terminal.Pause();
            break;
        case 5:
            if (TryRun([&] { Save(session, random); }))
            {
                m_terminal.Line("  Партия сохранена.", Color::eGreen);
                m_terminal.Pause();
            }
            break;
        case 6:
            m_screens.Help();
            m_terminal.Pause();
            break;
        case 9:
            newsFrom = session.GetJournal().GetEntries().size();
            TryRun([&] { session.EndDay(); });
            break;
        default:
            m_terminal.Error("такого приказа нет");
            m_terminal.Pause();
            break;
        }

        return true;
    }

    bool Game::ConfirmExit(const GameSession& session, const GameRandom& random)
    {
        m_terminal.Line("\n  Несохранённые сутки пропадут. Выйти?", Color::eYellow);
        m_terminal.MenuItem(1, "Сохранить и выйти");
        m_terminal.MenuItem(2, "Выйти без сохранения");
        m_terminal.MenuItem(0, "Остаться");
        switch (m_terminal.ReadNumber(0, 2))
        {
        case 1:
            return TryRun([&] { Save(session, random); });
        case 2:
            return true;
        default:
            return false;
        }
    }

    void Game::GiveAssignment(GameSession& session) const
    {
        const std::vector<Survivor*> alive = session.GetStation().GetAlive();
        m_terminal.Section("Кому дать задание?");
        int number{ 0 };
        for (const Survivor* const survivor : alive)
        {
            m_terminal.MenuItem(++number, std::format("{}, {} — {}", survivor->GetName(),
                Describe(survivor->GetProfession()), Describe(survivor->GetAssignment())));
        }

        m_terminal.MenuItem(0, "Назад");
        const int who = m_terminal.ReadNumber(0, static_cast<int>(alive.size()));
        if (who == 0)
        {
            return;
        }

        Survivor& chosen = *alive[static_cast<std::size_t>(who) - 1];
        const std::vector<AssignmentOption> options = session.GetAssignments(chosen);
        m_terminal.Section(std::format("{}: что делать?", chosen.GetName()));
        number = 0;
        for (const AssignmentOption& option : options)
        {
            m_terminal.MenuItem(++number, DescribeInDetail(option.assignment), option.blockReason);
        }

        m_terminal.MenuItem(0, "Назад");
        const int what = m_terminal.ReadNumber(0, static_cast<int>(options.size()));
        if (what > 0)
        {
            TryRun([&] { session.Assign(chosen, options[static_cast<std::size_t>(what) - 1].assignment); });
        }
    }

    void Game::Save(const GameSession& session, const GameRandom& random)
    {
        m_storage.Save(session, random);
        m_isCurrentSaved = true;
    }

    bool Game::TryRun(const std::function<void()>& action) const
    {
        try
        {
            action();
            return true;
        }
        catch (const StationError& error)
        {
            m_terminal.Error(error.what());
        }
        catch (const std::filesystem::filesystem_error&)
        {
            m_terminal.Error("файл недоступен");
        }
        m_terminal.Pause();
        return false;
    }

} // namespace space_station
