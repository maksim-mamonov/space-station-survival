#include "crew/expedition.hpp"
#include "engine/auto_player.hpp"
#include "engine/station_factory.hpp"
#include "persistence/game_storage.hpp"
#include "ships/pirate_ship.hpp"
#include "ships/rescue_shuttle.hpp"
#include "ships/trader_ship.hpp"
#include "station_errors.hpp"
#include "test_runner.hpp"
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <format>
#include <fstream>

#ifdef _WIN32
#define NOMINMAX // иначе windows.h подменит std::max макросом
#include <windows.h>
#endif

using namespace space_station;
using namespace space_station::tests;

namespace
{
    constexpr int LETHAL = 1000;
    const Supplies DEFAULT_STOCK{ 30, 30, 9, 15, 3 };

    SpaceStation MakeStation(const Supplies& stock = DEFAULT_STOCK)
    {
        return { "Тест", CreateModules(), CreateCrew(), stock };
    }

    // Станция и всё, что нужно кораблю
    struct Scene
    {
        SpaceStation station;
        FixedRandom random{ false };
        Journal journal{};
        GameContext context{ station, random, journal };

        explicit Scene(const Supplies& stock)
            : station{ MakeStation(stock) }
        {
        }
    };

    // Партия на обычной сложности с заданной случайностью
    struct Match
    {
        FixedRandom random{ true };
        Journal journal{};
        std::unique_ptr<GameSession> session{ GameSession::Start(AllDifficulties()[1], random, journal) };
    };

    // Временная папка, которая удаляется вместе с объектом
    class TemporaryFolder
    {
    private:
        std::filesystem::path m_path{};

    public:
        TemporaryFolder()
            : m_path{ std::filesystem::temp_directory_path()
                / std::format("space-station-tests-{}", std::chrono::steady_clock::now().time_since_epoch().count()) }
        {
        }

        ~TemporaryFolder()
        {
            std::error_code ignored{};
            std::filesystem::remove_all(m_path, ignored);
        }

        TemporaryFolder(const TemporaryFolder&) = delete;
        TemporaryFolder& operator=(const TemporaryFolder&) = delete;

        [[nodiscard]] const std::filesystem::path& Get() const
        {
            return m_path;
        }
    };

    void CheckRules(const SpaceStation& station)
    {
        const auto& crew = station.GetCrew();
        CheckTrue(std::ranges::all_of(crew, [](const Survivor& s) { return s.GetHealth() <= s.GetMaxHealth(); }),
            "здоровье не выше максимума");
        CheckTrue(std::ranges::all_of(crew, [](const Survivor& s) { return s.IsAlive() == (s.GetHealth() > 0); }),
            "статус согласован со здоровьем");
        CheckTrue(station.GetStock().Covers({}), "припасы не отрицательные");
        const auto busy = std::ranges::count_if(crew, [](const Survivor& s) { return !s.IsDoing<Rest>(); });
        CheckTrue(busy <= station.CountAlive(), "занятых не больше, чем живых");
    }

    // Компьютер играет не больше days суток; на каждом шаге проверяются правила
    void Play(GameSession& session, int days)
    {
        AutoPlayer player{ session };
        const int lastDay = session.GetDay() + days;
        while (session.GetPhase() != Phase::eFinished
            && (session.GetDay() < lastDay || session.GetPhase() == Phase::eShipVisit))
        {
            if (session.GetPhase() == Phase::eShipVisit)
            {
                session.ChooseShipAction(player.ChooseShipAction());
            }
            else
            {
                player.PlanDay();
                session.EndDay();
            }
            CheckRules(session.GetStation());
        }
    }

    void TestSuppliesAndSurvivors(TestRunner& runner)
    {
        std::cout << "Припасы и выжившие\n";
        runner.Run("Supplies: сложение, вычитание, умножение", [] {
            CheckEqual(Supplies{ 3, 5 }, Supplies{ 1, 2 } + Supplies{ 2, 3 }, "сумма");
            CheckEqual(Supplies{ 8, 8 }, Supplies{ 2, 2 } * 4, "умножение");
            CheckThrows<NotEnoughResource>([] { static_cast<void>(Supplies{ 1 } - Supplies{ 2 }); },
                "запас не уходит в минус");
        });
        runner.Run("Здоровье не превышает максимума", [] {
            Survivor survivor{ "Тест", Profession::ePilot, 80 };
            survivor.LoseHealth(10);
            survivor.Heal(500);
            CheckEqual(80, survivor.GetHealth(), "здоровье");
        });
        runner.Run("Погибшего нельзя вылечить", [] {
            Survivor survivor{ "Тест", Profession::ePilot };
            survivor.Wound(LETHAL);
            survivor.Cure(50);
            CheckEqual(Status::eDead, survivor.GetStatus(), "статус");
            CheckEqual(0, survivor.GetHealth(), "здоровье");
        });
    }

    void TestStationRules(TestRunner& runner)
    {
        std::cout << "Правила станции\n";
        runner.Run("Раненого и погибшего не отправить в экспедицию", [] {
            SpaceStation station = MakeStation();
            auto& crew = station.GetCrew();
            crew[0].Wound(10);
            crew[1].Wound(LETHAL);
            const GoOutside task{ &GetZone(ZoneId::eDebris) };
            CheckThrows<StationError>([&] { station.Assign(crew[0], task); }, "раненый");
            CheckThrows<StationError>([&] { station.Assign(crew[1], task); }, "погибший");
        });
        runner.Run("Расход кислорода не меньше числа живых при любом пайке", [] {
            SpaceStation station = MakeStation();
            CheckTrue(station.GetDailyUsage().oxygen >= station.CountAlive(), "обычный паёк");
            station.SetRationPolicy(std::make_unique<EmergencyRation>());
            CheckTrue(station.GetDailyUsage().oxygen >= station.CountAlive(), "режим экономии");
        });
        runner.Run("Ремонт невозможен без деталей, детали не обещают дважды", [] {
            SpaceStation station = MakeStation({ .parts = BaseModule::REPAIR_COST });
            auto& crew = station.GetCrew();
            auto& lifeSupport = station.Find<LifeSupportModule>();
            auto& defense = station.Find<DefenseModule>();
            lifeSupport.TakeDamage(40);
            defense.TakeDamage(40);
            station.Assign(crew[0], RepairOf{ &lifeSupport });
            CheckThrows<StationError>([&] { station.Assign(crew[1], RepairOf{ &defense }); }, "второй ремонт");
            station.Assign(crew[0], RepairOf{ &defense }); // замена своего задания разрешена
        });
        runner.Run("Разрушенный отсек не работает до полного восстановления", [] {
            const SpaceStation station = MakeStation();
            const auto& crew = station.GetCrew();
            auto& module = station.Find<LifeSupportModule>();
            module.TakeDamage(LETHAL);
            const Workers workers{ &crew[0] };
            for (int i{ 0 }; i < 3; ++i)
            {
                module.Repair(crew[1]);
            }
            CheckEqual(75, module.GetDurability(), "прочность после трёх ремонтов");
            CheckEqual(Supplies{}, module.DailyOutput(workers), "выработка при 75%");
            module.Repair(crew[1]);
            CheckTrue(!module.DailyOutput(workers).IsEmpty(), "после 100% отсек работает");
        });
        runner.Run("Лишнее не помещается на склад", [] {
            SpaceStation station = MakeStation();
            station.Receive({ .food = 1000 });
            CheckEqual(StorageModule::FULL_CAPACITY + 0, station.GetStock().food, "полный склад");
            station.Find<StorageModule>().TakeDamage(LETHAL);
            station.Receive({});
            CheckEqual(StorageModule::EMERGENCY_CAPACITY + 0, station.GetStock().food, "склад разрушен");
        });
    }

    void TestShips(TestRunner& runner)
    {
        std::cout << "Корабли\n";
        runner.Run("Пираты: энергии нет — защита не срабатывает, провизию забирают", [] {
            Scene scene{ { .food = 20 } };
            PirateShip ship{ "Тест", 30, scene.context };
            ship.Execute(ship.GetActions()[0]);
            CheckTrue(!scene.station.Find<DefenseModule>().IsActive(), "щит опущен");
            CheckEqual(12, scene.station.GetStock().food, "провизия");
            CheckEqual(70, scene.station.GetModules()[0]->GetDurability(), "прочность отсека");
            CheckTrue(ship.HasLeft(), "пираты улетели");
        });
        runner.Run("Пираты: щит с охранником выдерживает атаку", [] {
            Scene scene{ { .food = 20, .energy = 5 } };
            PirateShip ship{ "Тест", DefenseModule::SHIELD_STRENGTH + DefenseModule::GUARD_BONUS, scene.context };
            ship.Execute(ship.GetActions()[0]);
            CheckEqual(Supplies{ .food = 20 }, scene.station.GetStock(), "потрачена только энергия");
            CheckTrue(std::ranges::all_of(scene.station.GetModules(),
                          [](const auto& module) { return module->GetDurability() == BaseModule::MAX_DURABILITY; }),
                "отсеки целы");
        });
        runner.Run("Торговец: без нужных припасов обмен недоступен", [] {
            Scene scene{ { .food = 5 } };
            TraderShip ship{ "Тест", { { { .parts = 1 }, { .energy = 9 } } }, scene.context };
            const ShipAction trade = ship.GetActions()[0];
            CheckTrue(!trade.IsAvailable(), "обмен недоступен");
            CheckThrows<StationError>([&] { ship.Execute(trade); }, "обмен в обход интерфейса");
        });
        runner.Run("Торговец: предложение действует один раз", [] {
            Scene scene{ { .parts = 10 } };
            TraderShip ship{ "Тест", { { { .parts = 4 }, { .energy = 9 } } }, scene.context };
            ship.Execute(ship.GetActions()[0]);
            CheckEqual(Supplies{ .parts = 6, .energy = 9 }, scene.station.GetStock(), "запас после обмена");
            CheckTrue(ship.HasLeft(), "предложений больше нет");
        });
        runner.Run("Спасатели: эвакуация только при нужном запасе энергии", [] {
            Scene scene{ { .energy = 24 } };
            RescueShuttle ship{ "Тест", 25, scene.context };
            CheckTrue(!ship.GetActions()[0].IsAvailable(), "24 из 25");
            scene.station.Receive({ .energy = 1 });
            ship.Execute(ship.GetActions()[0]);
            CheckTrue(scene.station.IsEvacuated(), "эвакуация");
            CheckEqual(0, scene.station.GetStock().energy, "энергия передана");
        });
    }

    void TestSaves(TestRunner& runner)
    {
        runner.Run("Сохранение и загрузка: партия продолжается точно так же", [] {
            const TemporaryFolder folder{};
            const GameStorage storage{ folder.Get() };
            GameRandom random{ 77 };
            Journal journal{};
            const auto original = GameSession::Start(AllDifficulties()[1], random, journal);
            Play(*original, 5);
            storage.Save(*original, random);
            const LoadedGame restored = storage.Load();

            Play(*original, 100);
            Play(*restored.session, 100);
            CheckEqual(original->GetDay(), restored.session->GetDay(), "сутки");
            CheckEqual(original->GetOutcome(), restored.session->GetOutcome(), "исход");
            CheckEqual(original->GetStation().GetStock(), restored.session->GetStation().GetStock(), "припасы");
            CheckEqual(journal.GetEntries().size(), restored.journal->GetEntries().size(), "записей в журнале");

            // Отсек разрушили, пока в нём работали: сохранение всё равно открывается
            const Match damaged{};
            SpaceStation& station = damaged.session->GetStation();
            auto& lifeSupport = station.Find<LifeSupportModule>();
            damaged.session->Assign(station.GetCrew()[0], WorkIn{ &lifeSupport });
            lifeSupport.TakeDamage(LETHAL);
            storage.Save(*damaged.session, random);
            const LoadedGame reopened = storage.Load();
            CheckTrue(reopened.session->GetStation().GetCrew()[0].IsDoing<Rest>(),
                "работник разрушенного отсека свободен");
        });
        runner.Run("Повреждённое сохранение — понятная ошибка, а не сбой", [] {
            const TemporaryFolder folder{};
            const GameStorage storage{ folder.Get() };
            const Match match{};
            const GameRandom random{ 1 };
            const std::string good = SaveToText(*match.session, random);

            // Не сохранение, пустой файл, обрезанный файл, здоровье больше максимума
            std::string sick = good;
            const std::size_t position = sick.find("\t100\t100\t");
            sick.replace(position, 9, "\t100\t999\t");
            for (const std::string& text : { std::string{ "это не сохранение" }, std::string{},
                     good.substr(0, good.size() / 3), sick })
            {
                std::ofstream{ folder.Get() / "save.txt", std::ios::binary } << text;
                CheckThrows<StationError>([&] { static_cast<void>(storage.Load()); }, "повреждённый файл");
            }
        });
    }

    void TestSession(TestRunner& runner)
    {
        std::cout << "Партия\n";
        runner.Run("Ранение и лечение: «Ранен» → медотсек → «Здоров», минус единица медикаментов", [] {
            const Match match{};
            SpaceStation& station = match.session->GetStation();
            Survivor& patient = station.GetCrew()[2];
            patient.Wound(30);
            const int medicine = station.GetStock().medicine;
            match.session->Assign(patient, Treatment{});
            match.session->EndDay();
            CheckEqual(Status::eHealthy, patient.GetStatus(), "статус");
            CheckEqual(medicine - 1, station.GetStock().medicine, "медикаменты");
        });
        runner.Run("Экспедиция возвращается к концу суток с добычей", [] {
            const Match match{}; // при максимуме Chance не срабатывает
            SpaceStation& station = match.session->GetStation();
            const Zone& zone = GetZone(ZoneId::eDebris);
            const int parts = station.GetStock().parts;
            match.session->Assign(station.GetCrew()[0], GoOutside{ &zone });
            match.session->EndDay();
            CheckEqual(parts + zone.maxLoot.parts, station.GetStock().parts, "детали");
            CheckTrue(station.GetCrew()[0].IsDoing<Rest>(), "задание снято");
        });
        runner.Run("Гибель экипажа — поражение, после него ходить нельзя", [] {
            const Match match{};
            for (Survivor& survivor : match.session->GetStation().GetCrew())
            {
                survivor.LoseHealth(LETHAL);
            }
            match.session->EndDay();
            CheckEqual(Outcome::eCrewDead, match.session->GetOutcome(), "исход");
            CheckThrows<StationError>([&] { match.session->EndDay(); }, "ход после конца партии");
        });
        runner.Run("Разрушение всех отсеков — поражение", [] {
            const Match match{};
            for (const auto& module : match.session->GetStation().GetModules())
            {
                module->TakeDamage(LETHAL);
            }
            match.session->EndDay();
            CheckEqual(Outcome::eStationLost, match.session->GetOutcome(), "исход");
        });
        TestSaves(runner);
    }

    void TestBalance(TestRunner& runner)
    {
        std::cout << "Баланс: по 500 партий компьютерного игрока\n";
        for (const Difficulty& difficulty : AllDifficulties())
        {
            runner.Run(
                std::format("Сложность «{}»: правила не нарушаются, партии заканчиваются", difficulty.name), [&] {
                    constexpr int GAMES = 500;
                    int wins{ 0 };
                    int days{ 0 };
                    int saved{ 0 };
                    for (int seed{ 1 }; seed <= GAMES; ++seed)
                    {
                        GameRandom random{ static_cast<std::uint64_t>(seed) };
                        Journal journal{};
                        const auto session = GameSession::Start(difficulty, random, journal);
                        Play(*session, 200);
                        CheckTrue(session->GetPhase() == Phase::eFinished, std::format("партия {} закончилась", seed));
                        days += session->GetDay();
                        if (session->GetOutcome() == Outcome::eEvacuated)
                        {
                            ++wins;
                            saved += session->GetStation().CountAlive();
                        }
                    }

                    std::cout << std::format(
                        "           эвакуаций {:.0f}%, в среднем {:.1f} сут., выживших при победе {:.1f} из 5\n",
                        wins * 100.0 / GAMES, days / static_cast<double>(GAMES),
                        saved / static_cast<double>(std::max(1, wins)));
                    CheckTrue(wins > 0, "победить можно");
                });
        }
    }
} // namespace

int main()
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

    TestRunner runner{};
    TestSuppliesAndSurvivors(runner);
    TestStationRules(runner);
    TestShips(runner);
    TestSession(runner);
    TestBalance(runner);
    runner.PrintSummary();
    return runner.AllPassed() ? 0 : 1;
}
