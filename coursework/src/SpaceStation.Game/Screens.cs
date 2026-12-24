namespace SpaceStationSurvival;

/// <summary>Экраны игры: только показывают состояние, ничего не меняют.</summary>
public sealed class Screens
{
    private readonly Terminal _terminal;

    public Screens(Terminal terminal) => _terminal = terminal;

    public void Dashboard(GameSession session)
    {
        SpaceStation station = session.Station;
        _terminal.Title($"СУТКИ {session.Day} · станция «{station.Name}» · сложность {session.Difficulty.Name}");
        PrintStock(session);
        PrintModules(station);
        PrintCrew(station);
    }

    public void News(GameSession session, int fromEntry)
    {
        List<JournalEntry> news = session.Journal.Entries.Skip(fromEntry).ToList();
        if (news.Count == 0)
        {
            return;
        }

        _terminal.Section("Бортовой журнал");
        foreach (JournalEntry entry in news)
        {
            Entry(entry);
        }
    }

    public void FullJournal(GameSession session)
    {
        _terminal.Clear();
        _terminal.Title("БОРТОВОЙ ЖУРНАЛ");
        foreach (IGrouping<int, JournalEntry> day in session.Journal.Entries.GroupBy(entry => entry.Day).TakeLast(7))
        {
            _terminal.Section($"Сутки {day.Key}");
            foreach (JournalEntry entry in day)
            {
                Entry(entry);
            }
        }
    }

    public void ShipVisit(Ship ship)
    {
        _terminal.Section($"У станции {ship.Kind} «{ship.CallSign}»");
        _terminal.Line($"  — {ship.Greeting}", ConsoleColor.Yellow);
    }

    public void Finish(GameSession session)
    {
        bool isWin = session.Outcome == Outcome.Evacuated;
        _terminal.Line();
        _terminal.Title(isWin ? "ПОБЕДА: ЭКИПАЖ ЭВАКУИРОВАН" : "ПОРАЖЕНИЕ: " + Texts.Of(session.Outcome).ToUpperInvariant());
        _terminal.Line($"  Прожито суток: {session.Day}");
        _terminal.Line($"  Выжили: {(isWin ? Names(session.Station.Alive) : "никто")}");
        _terminal.Line($"  Очки: {session.Score}", isWin ? ConsoleColor.Green : ConsoleColor.Red);
    }

    public void Records(IReadOnlyList<ScoreRecord> records)
    {
        _terminal.Clear();
        _terminal.Title("ЛУЧШИЕ ПАРТИИ");
        if (records.Count == 0)
        {
            _terminal.Line("\n  Пока ни одной законченной партии.");
            return;
        }

        _terminal.Line($"\n   №   Очки  Сутки  Выжили  {"Сложность",-10} {"Исход",-20} Дата", ConsoleColor.White);
        foreach ((int index, ScoreRecord record) in records.Index())
        {
            _terminal.Line($"  {index + 1,2}  {record.Score,5}  {record.Days,5}  {record.Survivors,6}  " +
                $"{record.Difficulty,-10} {Texts.Of(record.Outcome),-20} {record.Date:dd.MM.yyyy HH:mm}");
        }
    }

    public void Help()
    {
        _terminal.Clear();
        _terminal.Title("КАК ИГРАТЬ");
        _terminal.Line($"""

              Вы — система управления повреждённой станцией. Дождитесь спасательного челнока
              и накопите энергию на стыковку, пока экипаж жив.

              Сутки: паёк → происшествие → визит корабля → ваши приказы → конец суток.
              Каждому выжившему — одно задание. Работа в отсеке сохраняется на следующие сутки,
              ремонт, лечение и экспедиции назначаются заново.

              Реактор даёт энергию, жизнеобеспечение — кислород, оранжерея — провизию.
              Работники увеличивают выработку, специалист — ещё сильнее.
              Жизнеобеспечение тратит 3 энергии в сутки, оранжерея — 1. Нет энергии — отсек стоит.
              Ремонт стоит {BaseModule.RepairCost} детали и возвращает {BaseModule.RepairAmount}% прочности, инженер — на {BaseModule.EngineerRepairBonus}% больше.
              Разрушенный отсек (0%) не работает, пока его не починят до 100%.
              Раненый слабеет каждые сутки. Лечение тратит медикамент, здоровый врач лечит лучше.
              На складе помещается {StorageModule.FullCapacity} ед. каждого ресурса, если он разрушен — {StorageModule.EmergencyCapacity}.

              Инженер: реактор, жизнеобеспечение, ремонт.   Ботаник: оранжерея.
              Врач: лечение, раннее выявление болезней.     Пилот: больше добычи в экспедициях.
              Охранник: вдвое меньше риск в экспедициях, усиливает щит, пока здоров.

              Победа — эвакуация. Поражение — гибель экипажа или разрушение всех отсеков.
            """);
    }

    public static string Names(IEnumerable<Survivor> survivors) =>
        string.Join(", ", survivors.Select(survivor => survivor.Name));

    private void Entry(JournalEntry entry) => _terminal.Line($"  • {entry.Text}", Texts.ColorOf(entry.Kind));

    private void PrintStock(GameSession session)
    {
        SpaceStation station = session.Station;
        Supplies stock = station.Stock;
        Supplies usage = station.DailyUsage;
        int capacity = station.Storage.Capacity;

        _terminal.Section($"Припасы (склад вмещает {capacity} каждого вида, {station.RationPolicy.Name})");
        PrintResource("Кислород", stock.Oxygen, capacity, DaysNote(stock.Oxygen, usage.Oxygen));
        PrintResource("Провизия", stock.Food, capacity, DaysNote(stock.Food, usage.Food));
        PrintResource("Энергия", stock.Energy, capacity, RescueNote(session));
        PrintResource("Детали", stock.Parts, capacity, $"хватит на ремонтов: {stock.Parts / BaseModule.RepairCost}");
        PrintResource("Медикаменты", stock.Medicine, capacity, "");
    }

    private void PrintResource(string name, int amount, int capacity, string note)
    {
        _terminal.Write($"  {name,-13}{amount,3}  ");
        _terminal.Bar(Math.Min(amount, capacity), capacity);
        _terminal.Line($"  {note}", ConsoleColor.DarkGray);
    }

    private static string DaysNote(int stock, int usage) =>
        usage == 0 ? "" : $"паёк {usage} в сутки, запаса на {stock / usage} сут.";

    private static string RescueNote(GameSession session) =>
        $"челнок: сутки {session.NextRescueDay}, нужно {session.Difficulty.RescueEnergy}";

    private void PrintModules(SpaceStation station)
    {
        _terminal.Section("Отсеки");
        foreach (BaseModule module in station.Modules)
        {
            List<Survivor> workers = station.WorkersOf(module);
            _terminal.Write($"  {module.Serial}  {module.Name,-17}");
            _terminal.Bar(module.Durability, BaseModule.MaxDurability);
            _terminal.Write($" {module.Durability,3}%  ");
            if (module.IsDestroyed)
            {
                _terminal.Line("РАЗРУШЕН", ConsoleColor.Red);
                continue;
            }

            Supplies output = module.DailyOutput(workers);
            string state = module is LifeSupportModule { IsActive: false } ? "выключено"
                : output.IsEmpty ? module.Purpose
                : $"за сутки: {output}";
            string people = workers.Count == 0 ? "" : $" ({Names(workers)})";
            _terminal.Line(state + people, ConsoleColor.DarkGray);
        }
    }

    private void PrintCrew(SpaceStation station)
    {
        _terminal.Section("Экипаж");
        foreach (Survivor survivor in station.Crew)
        {
            _terminal.Write($"  {survivor.Name,-9}{Texts.Of(survivor.Profession),-10}",
                survivor.IsAlive ? ConsoleColor.Gray : ConsoleColor.DarkGray);
            _terminal.Bar(survivor.Health, survivor.MaxHealth);
            _terminal.Write($" {survivor.Health,3}/{survivor.MaxHealth,-3}  ");
            _terminal.Write($"{Texts.Of(survivor.Status),-8}", survivor.Status switch
            {
                Status.Healthy => ConsoleColor.Green,
                Status.Wounded => ConsoleColor.Yellow,
                _ => ConsoleColor.Red,
            });
            _terminal.Line(survivor.IsAlive ? Texts.Of(survivor.Assignment) : "", ConsoleColor.Cyan);
        }
    }
}
