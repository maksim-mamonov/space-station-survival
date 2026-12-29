namespace SpaceStationSurvival;

/// <summary>Меню и ход партии: переводит выбор игрока в вызовы GameSession.</summary>
public sealed class Game
{
    private const int DemoDelayMilliseconds = 700;

    private readonly Terminal _terminal;
    private readonly Screens _screens;
    private readonly GameStorage _storage;

    /// <summary>Чьё сохранение лежит в файле: чужое не удаляем, когда заканчивается другая партия.</summary>
    private GameSession? _savedSession;

    public Game(Terminal terminal, GameStorage storage)
    {
        _terminal = terminal;
        _screens = new Screens(terminal);
        _storage = storage;
    }

    public void ShowMainMenu()
    {
        while (true)
        {
            _terminal.Clear();
            _terminal.Title("SPACE STATION SURVIVAL");
            _terminal.Line("\n  Авария на станции «Рассвет». Экипаж ждёт спасателей.\n");
            _terminal.MenuItem(1, "Новая партия");
            _terminal.MenuItem(2, "Продолжить", _storage.HasSave ? null : "нет сохранения");
            _terminal.MenuItem(3, "Как играть");
            _terminal.MenuItem(4, "Лучшие партии");
            _terminal.MenuItem(5, "Показательная партия (играет компьютер)");
            _terminal.MenuItem(0, "Выход");

            switch (_terminal.ReadNumber(0, 5))
            {
                case 0:
                    return;
                case 1:
                    StartNew();
                    break;
                case 2:
                    TryRun(Continue);
                    break;
                case 3:
                    _screens.Help();
                    _terminal.Pause();
                    break;
                case 4:
                    TryRun(() => _screens.Records(_storage.LoadRecords()));
                    _terminal.Pause();
                    break;
                case 5:
                    PlayDemo(NewSeed());
                    _terminal.Pause();
                    break;
            }
        }
    }

    /// <summary>Партию ведёт AutoPlayer, на экране — то же, что видит человек.</summary>
    public void PlayDemo(ulong seed)
    {
        GameSession session = GameSession.Start(Difficulty.All[1], new GameRandom(seed), new Journal());
        var player = new AutoPlayer(session);
        int shown = 0;

        while (session.Phase != Phase.Finished)
        {
            if (session.Phase == Phase.ShipVisit)
            {
                Ship ship = session.Ship!;
                ShipAction action = player.ChooseShipAction();
                _screens.News(session, shown);
                shown = session.Journal.Entries.Count;
                _screens.ShipVisit(ship);
                _terminal.Line($"  Решение: {action.Title}", ConsoleColor.Cyan);
                session.ChooseShipAction(action);
                continue;
            }

            player.PlanDay();
            _terminal.Line();
            _screens.Dashboard(session);
            _screens.News(session, shown);
            shown = session.Journal.Entries.Count;
            if (!Console.IsOutputRedirected)
            {
                Thread.Sleep(DemoDelayMilliseconds);
            }

            session.EndDay();
        }

        _screens.News(session, shown);
        _screens.Finish(session);
    }

    private static ulong NewSeed() => (ulong)Random.Shared.NextInt64();

    private void StartNew()
    {
        _terminal.Clear();
        _terminal.Title("НОВАЯ ПАРТИЯ");
        _terminal.Section("Сложность");
        foreach ((int index, Difficulty item) in Difficulty.All.Index())
        {
            _terminal.MenuItem(index + 1, $"{item.Name,-9} запас: {item.StartStock}; " +
                $"челнок на сутки {item.RescueDay}, {item.RescueEnergy} энергии");
        }

        _terminal.MenuItem(0, "Назад");
        int choice = _terminal.ReadNumber(0, Difficulty.All.Count);
        if (choice > 0)
        {
            var random = new GameRandom(NewSeed());
            Play(GameSession.Start(Difficulty.All[choice - 1], random, new Journal()), random);
        }
    }

    private void Continue()
    {
        if (!_storage.HasSave)
        {
            throw new StationException("сохранённой партии нет");
        }

        (GameSession session, GameRandom random) = SaveMapper.FromData(_storage.Load(), new Journal());
        _savedSession = session;
        Play(session, random);
    }

    private void Play(GameSession session, GameRandom random)
    {
        int newsFrom = FirstEntryOfDay(session);
        while (session.Phase != Phase.Finished)
        {
            if (session.Phase == Phase.ShipVisit)
            {
                MeetShip(session, newsFrom);
                continue;
            }

            _terminal.Clear();
            _screens.Dashboard(session);
            _screens.News(session, newsFrom);
            if (!PlanDay(session, random, ref newsFrom))
            {
                return;
            }
        }

        _terminal.Clear();
        _screens.News(session, newsFrom);
        _screens.Finish(session);
        TryRun(() =>
        {
            if (_savedSession == session)
            {
                _storage.DeleteSave(); // законченную партию продолжить нельзя
            }

            int saved = session.Outcome == Outcome.Evacuated ? session.Station.Alive.Count() : 0;
            _storage.AddRecord(new ScoreRecord(
                DateTime.Now, session.Difficulty.Name, session.Day, session.Outcome, saved, session.Score));
        });
        _terminal.Pause();
    }

    private static int FirstEntryOfDay(GameSession session) =>
        session.Journal.Entries.TakeWhile(entry => entry.Day < session.Day).Count();

    private void MeetShip(GameSession session, int newsFrom)
    {
        _terminal.Clear();
        _screens.Dashboard(session);
        _screens.News(session, newsFrom);
        _screens.ShipVisit(session.Ship!);

        IReadOnlyList<ShipAction> actions = session.Ship!.GetActions();
        foreach ((int index, ShipAction action) in actions.Index())
        {
            _terminal.MenuItem(index + 1, action.Title, action.BlockReason);
        }

        ShipAction choice = actions[_terminal.ReadNumber(1, actions.Count) - 1];
        TryRun(() => session.ChooseShipAction(choice));
    }

    /// <returns>false — игрок вышел в главное меню.</returns>
    private bool PlanDay(GameSession session, GameRandom random, ref int newsFrom)
    {
        SpaceStation station = session.Station;
        int idle = station.Alive.Count(survivor => survivor.Assignment is Rest);

        _terminal.Section("Приказы");
        _terminal.MenuItem(1, $"Дать задание{(idle > 0 ? $" (отдыхают: {idle})" : "")}");
        _terminal.MenuItem(2, station.RationPolicy is NormalRation
            ? "Перейти на режим экономии (паёк вдвое меньше, здоровье падает)"
            : "Вернуть обычный паёк");
        _terminal.MenuItem(3, station.LifeSupport.IsActive
            ? "Выключить жизнеобеспечение (сберечь энергию)"
            : "Включить жизнеобеспечение");
        _terminal.MenuItem(4, "Журнал за неделю");
        _terminal.MenuItem(5, "Сохранить партию");
        _terminal.MenuItem(6, "Как играть");
        _terminal.MenuItem(9, "Завершить сутки");
        _terminal.MenuItem(0, "В главное меню");

        switch (_terminal.ReadNumber(0, 9))
        {
            case 0:
                _terminal.Line("\n  Несохранённые сутки пропадут. Выйти?", ConsoleColor.Yellow);
                _terminal.MenuItem(1, "Сохранить и выйти");
                _terminal.MenuItem(2, "Выйти без сохранения");
                _terminal.MenuItem(0, "Остаться");
                int exit = _terminal.ReadNumber(0, 2);
                return exit switch
                {
                    1 => !TryRun(() => Save(session, random)),
                    2 => false,
                    _ => true,
                };
            case 1:
                GiveAssignment(session);
                break;
            case 2:
                IRationPolicy next = station.RationPolicy is NormalRation ? new EmergencyRation() : new NormalRation();
                TryRun(() => session.SetRation(next));
                break;
            case 3:
                TryRun(session.ToggleLifeSupport);
                break;
            case 4:
                _screens.FullJournal(session);
                _terminal.Pause();
                break;
            case 5:
                if (TryRun(() => Save(session, random)))
                {
                    _terminal.Line("  Партия сохранена.", ConsoleColor.Green);
                    _terminal.Pause();
                }

                break;
            case 6:
                _screens.Help();
                _terminal.Pause();
                break;
            case 9:
                newsFrom = session.Journal.Entries.Count;
                TryRun(session.EndDay);
                break;
            default:
                _terminal.Error("такого приказа нет");
                _terminal.Pause();
                break;
        }

        return true;
    }

    private void Save(GameSession session, GameRandom random)
    {
        _storage.Save(SaveMapper.ToData(session, random));
        _savedSession = session;
    }

    private void GiveAssignment(GameSession session)
    {
        List<Survivor> alive = session.Station.Alive.ToList();
        _terminal.Section("Кому дать задание?");
        foreach ((int index, Survivor survivor) in alive.Index())
        {
            _terminal.MenuItem(index + 1, $"{survivor.Name}, {Texts.Of(survivor.Profession)} — {Texts.Of(survivor.Assignment)}");
        }

        _terminal.MenuItem(0, "Назад");
        int who = _terminal.ReadNumber(0, alive.Count);
        if (who == 0)
        {
            return;
        }

        Survivor chosen = alive[who - 1];
        IReadOnlyList<(Assignment Assignment, string? BlockReason)> options = session.GetAssignments(chosen);
        _terminal.Section($"{chosen.Name}: что делать?");
        foreach ((int index, (Assignment assignment, string? blockReason)) in options.Index())
        {
            _terminal.MenuItem(index + 1, Texts.Details(assignment), blockReason);
        }

        _terminal.MenuItem(0, "Назад");
        int what = _terminal.ReadNumber(0, options.Count);
        if (what > 0)
        {
            TryRun(() => session.Assign(chosen, options[what - 1].Assignment));
        }
    }

    /// <summary>Нарушение правил и ошибки файлов показываем игроку и продолжаем игру.</summary>
    private bool TryRun(Action action)
    {
        try
        {
            action();
            return true;
        }
        catch (Exception error) when (error is StationException or IOException or UnauthorizedAccessException)
        {
            _terminal.Error(error.Message);
            _terminal.Pause();
            return false;
        }
    }
}
