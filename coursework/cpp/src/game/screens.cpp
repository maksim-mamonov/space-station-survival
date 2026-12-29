#include "screens.hpp"
#include "texts.hpp"
#include <algorithm>
#include <format>
#include <set>

namespace space_station
{

    namespace
    {
        constexpr std::size_t JOURNAL_DAYS = 7;

        std::string GetDaysNote(int stock, int usage)
        {
            return usage == 0 ? "" : std::format("паёк {} в сутки, запаса на {} сут.", usage, stock / usage);
        }

        std::string GetModuleNote(const BaseModule& module, const Workers& workers)
        {
            const auto* const lifeSupport = dynamic_cast<const LifeSupportModule*>(&module);
            const Supplies output = module.DailyOutput(workers);
            std::string note = lifeSupport != nullptr && !lifeSupport->IsActive() ? "выключено"
                : output.IsEmpty()                                               ? module.GetPurpose()
                                                                                 : "за сутки: " + output.ToString();
            if (!workers.empty())
            {
                note += std::format(" ({})", JoinNames(workers));
            }
            return note;
        }
    } // namespace

    void Screens::Dashboard(GameSession& session) const
    {
        const SpaceStation& station = session.GetStation();
        m_terminal.Title(std::format("СУТКИ {} · станция «{}» · сложность {}", session.GetDay(), station.GetName(),
            session.GetDifficulty().name));
        PrintStock(session);
        PrintModules(station);
        PrintCrew(station);
    }

    void Screens::News(const GameSession& session, std::size_t fromEntry) const
    {
        const auto& entries = session.GetJournal().GetEntries();
        if (fromEntry >= entries.size())
        {
            return;
        }

        m_terminal.Section("Бортовой журнал");
        for (std::size_t i{ fromEntry }; i < entries.size(); ++i)
        {
            PrintEntry(entries[i]);
        }
    }

    void Screens::FullJournal(const GameSession& session) const
    {
        const auto& entries = session.GetJournal().GetEntries();
        std::set<int> days{};
        for (const JournalEntry& entry : entries)
        {
            days.insert(entry.day);
        }
        while (days.size() > JOURNAL_DAYS)
        {
            days.erase(days.begin());
        }

        m_terminal.Clear();
        m_terminal.Title("БОРТОВОЙ ЖУРНАЛ");
        for (const int day : days)
        {
            m_terminal.Section(std::format("Сутки {}", day));
            for (const JournalEntry& entry : entries)
            {
                if (entry.day == day)
                {
                    PrintEntry(entry);
                }
            }
        }
    }

    void Screens::ShipVisit(const Ship& ship) const
    {
        m_terminal.Section(std::format("У станции {} «{}»", ship.GetKind(), ship.GetCallSign()));
        m_terminal.Line(std::format("  — {}", ship.GetGreeting()), Color::eYellow);
    }

    void Screens::Finish(GameSession& session) const
    {
        const Outcome outcome = session.GetOutcome();
        const bool isWin = outcome == Outcome::eEvacuated;
        m_terminal.Line();
        m_terminal.Title(isWin              ? "ПОБЕДА: ЭКИПАЖ ЭВАКУИРОВАН"
                : outcome == Outcome::eCrewDead ? "ПОРАЖЕНИЕ: ЭКИПАЖ ПОГИБ"
                                                : "ПОРАЖЕНИЕ: СТАНЦИЯ РАЗРУШЕНА");
        m_terminal.Line(std::format("  Прожито суток: {}", session.GetDay()));
        m_terminal.Line(
            std::format("  Выжили: {}", isWin ? JoinNames(session.GetStation().GetAlive()) : std::string{ "никто" }));
        m_terminal.Line(std::format("  Очки: {}", session.GetScore()), isWin ? Color::eGreen : Color::eRed);
    }

    void Screens::Records(const std::vector<ScoreRecord>& records) const
    {
        m_terminal.Clear();
        m_terminal.Title("ЛУЧШИЕ ПАРТИИ");
        if (records.empty())
        {
            m_terminal.Line("\n  Пока ни одной законченной партии.");
            return;
        }

        m_terminal.Line(std::format("\n   №   Очки  Сутки  Выжили  {} {} Дата", PadRight("Сложность", 10),
                            PadRight("Исход", 20)),
            Color::eWhite);
        int place{ 0 };
        for (const ScoreRecord& record : records)
        {
            m_terminal.Line(std::format("  {:>2}  {:>5}  {:>5}  {:>6}  {} {} {}", ++place, record.score, record.days,
                record.survivors, PadRight(record.difficulty, 10), PadRight(Describe(record.outcome), 20),
                record.date));
        }
    }

    void Screens::Help() const
    {
        m_terminal.Clear();
        m_terminal.Title("КАК ИГРАТЬ");
        m_terminal.Line(std::format(R"(
  Вы — система управления повреждённой станцией. Дождитесь спасательного челнока
  и накопите энергию на стыковку, пока экипаж жив.

  Сутки: паёк → происшествие → визит корабля → ваши приказы → конец суток.
  Каждому выжившему — одно задание. Работа в отсеке сохраняется на следующие сутки,
  ремонт, лечение и экспедиции назначаются заново.

  Реактор даёт энергию, жизнеобеспечение — кислород, оранжерея — провизию.
  Работники увеличивают выработку, специалист — ещё сильнее.
  Жизнеобеспечение тратит 3 энергии в сутки, оранжерея — 1. Нет энергии — отсек стоит.
  Ремонт стоит {} детали и возвращает {}% прочности, инженер — на {}% больше.
  Разрушенный отсек (0%) не работает, пока его не починят до 100%.
  Раненый слабеет каждые сутки. Лечение тратит медикамент, здоровый врач лечит лучше.
  На складе помещается {} ед. каждого ресурса, если он разрушен — {}.

  Инженер: реактор, жизнеобеспечение, ремонт.   Ботаник: оранжерея.
  Врач: лечение, раннее выявление болезней.     Пилот: больше добычи в экспедициях.
  Охранник: вдвое меньше риск в экспедициях, усиливает щит, пока здоров.

  Победа — эвакуация. Поражение — гибель экипажа или разрушение всех отсеков.)",
            BaseModule::REPAIR_COST, BaseModule::REPAIR_AMOUNT, BaseModule::ENGINEER_REPAIR_BONUS,
            StorageModule::FULL_CAPACITY, StorageModule::EMERGENCY_CAPACITY));
    }

    void Screens::PrintEntry(const JournalEntry& entry) const
    {
        m_terminal.Line(std::format("  • {}", entry.text), GetColor(entry.kind));
    }

    void Screens::PrintStock(const GameSession& session) const
    {
        const SpaceStation& station = session.GetStation();
        const Supplies& stock = station.GetStock();
        const Supplies usage = station.GetDailyUsage();
        const int capacity = station.Find<StorageModule>().GetCapacity();

        m_terminal.Section(std::format(
            "Припасы (склад вмещает {} каждого вида, {})", capacity, station.GetRationPolicy().GetName()));
        PrintResource("Кислород", stock.oxygen, capacity, GetDaysNote(stock.oxygen, usage.oxygen));
        PrintResource("Провизия", stock.food, capacity, GetDaysNote(stock.food, usage.food));
        PrintResource("Энергия", stock.energy, capacity,
            std::format("челнок: сутки {}, нужно {}", session.GetNextRescueDay(), session.GetDifficulty().rescueEnergy));
        PrintResource("Детали", stock.parts, capacity,
            std::format("хватит на ремонтов: {}", stock.parts / BaseModule::REPAIR_COST));
        PrintResource("Медикаменты", stock.medicine, capacity, "");
    }

    void Screens::PrintResource(std::string_view name, int amount, int capacity, std::string_view note) const
    {
        m_terminal.Write(std::format("  {}{}  ", PadRight(name, 13), PadLeft(amount, 3)));
        m_terminal.Bar(std::min(amount, capacity), capacity);
        m_terminal.Line(std::format("  {}", note), Color::eDarkGray);
    }

    void Screens::PrintModules(const SpaceStation& station) const
    {
        m_terminal.Section("Отсеки");
        for (const auto& module : station.GetModules())
        {
            m_terminal.Write(std::format("  {}  {}", module->GetSerial(), PadRight(module->GetName(), 17)));
            m_terminal.Bar(module->GetDurability(), BaseModule::MAX_DURABILITY);
            m_terminal.Write(std::format(" {}%  ", PadLeft(module->GetDurability(), 3)));
            if (module->IsDestroyed())
            {
                m_terminal.Line("РАЗРУШЕН", Color::eRed);
                continue;
            }
            m_terminal.Line(GetModuleNote(*module, station.WorkersOf(*module)), Color::eDarkGray);
        }
    }

    void Screens::PrintCrew(const SpaceStation& station) const
    {
        m_terminal.Section("Экипаж");
        for (const Survivor& survivor : station.GetCrew())
        {
            m_terminal.Write(std::format("  {}{}", PadRight(survivor.GetName(), 9),
                                 PadRight(Describe(survivor.GetProfession()), 10)),
                survivor.IsAlive() ? Color::eGray : Color::eDarkGray);
            m_terminal.Bar(survivor.GetHealth(), survivor.GetMaxHealth());
            m_terminal.Write(std::format(" {}/{:<3}  ", PadLeft(survivor.GetHealth(), 3), survivor.GetMaxHealth()));
            m_terminal.Write(PadRight(Describe(survivor.GetStatus()), 8), GetColor(survivor.GetStatus()));
            m_terminal.Line(survivor.IsAlive() ? Describe(survivor.GetAssignment()) : "", Color::eCyan);
        }
    }

} // namespace space_station
