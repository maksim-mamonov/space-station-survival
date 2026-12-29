using System.Text;
using SpaceStationSurvival;
using SpaceStationSurvival.Tests;

Console.OutputEncoding = Encoding.UTF8;
var runner = new TestRunner();

Console.WriteLine("Припасы и выжившие");
runner.Run("Supplies: сложение, вычитание, умножение", () =>
{
    Check.Equal(new Supplies(3, 5), new Supplies(1, 2) + new Supplies(2, 3), "сумма");
    Check.Equal(new Supplies(8, 8), new Supplies(2, 2) * 4, "умножение");
    Check.Throws<NotEnoughResourceException>(() => _ = new Supplies(1) - new Supplies(2), "запас не уходит в минус");
});
runner.Run("Здоровье не превышает максимума", () =>
{
    var survivor = new Survivor("Тест", Profession.Pilot, 80);
    survivor.LoseHealth(10);
    survivor.Heal(500);
    Check.Equal(80, survivor.Health, "здоровье");
});
runner.Run("Погибшего нельзя вылечить", () =>
{
    var survivor = new Survivor("Тест", Profession.Pilot);
    survivor.Wound(1000);
    survivor.Cure(50);
    Check.Equal(Status.Dead, survivor.Status, "статус");
    Check.Equal(0, survivor.Health, "здоровье");
});

Console.WriteLine("Правила станции");
runner.Run("Раненого и погибшего не отправить в экспедицию", () =>
{
    SpaceStation station = NewStation();
    station.Crew[0].Wound(10);
    station.Crew[1].Wound(1000);
    Check.Throws<StationException>(() => station.Assign(station.Crew[0], new GoOutside(Zone.All[0])), "раненый");
    Check.Throws<StationException>(() => station.Assign(station.Crew[1], new GoOutside(Zone.All[0])), "погибший");
});
runner.Run("Расход кислорода не меньше числа живых при любом пайке", () =>
{
    SpaceStation station = NewStation();
    foreach (IRationPolicy policy in new IRationPolicy[] { new NormalRation(), new EmergencyRation() })
    {
        station.RationPolicy = policy;
        Check.True(station.DailyUsage.Oxygen >= station.Alive.Count(), policy.Name);
    }
});
runner.Run("Ремонт невозможен без деталей, детали не обещают дважды", () =>
{
    SpaceStation station = NewStation(new Supplies(Parts: BaseModule.RepairCost));
    station.LifeSupport.TakeDamage(40);
    station.Defense.TakeDamage(40);
    station.Assign(station.Crew[0], new RepairOf(station.LifeSupport));
    Check.Throws<StationException>(() => station.Assign(station.Crew[1], new RepairOf(station.Defense)), "второй ремонт");
    station.Assign(station.Crew[0], new RepairOf(station.Defense)); // замена своего задания разрешена
});
runner.Run("Разрушенный отсек не работает до полного восстановления", () =>
{
    SpaceStation station = NewStation();
    LifeSupportModule module = station.LifeSupport;
    module.TakeDamage(1000);
    var workers = new List<Survivor> { station.Crew[0] };
    module.Repair(station.Crew[1]);
    module.Repair(station.Crew[1]);
    module.Repair(station.Crew[1]);
    Check.Equal(75, module.Durability, "прочность после трёх ремонтов");
    Check.Equal(default, module.DailyOutput(workers), "выработка при 75%");
    module.Repair(station.Crew[1]);
    Check.True(!module.DailyOutput(workers).IsEmpty, "после 100% отсек работает");
});
runner.Run("Лишнее не помещается на склад", () =>
{
    SpaceStation station = NewStation();
    station.Receive(new Supplies(Food: 1000));
    Check.Equal(StorageModule.FullCapacity, station.Stock.Food, "полный склад");
    station.Storage.TakeDamage(1000);
    station.Receive(default);
    Check.Equal(StorageModule.EmergencyCapacity, station.Stock.Food, "склад разрушен");
});

Console.WriteLine("Корабли");
runner.Run("Пираты: энергии нет — защита не срабатывает, провизию забирают", () =>
{
    (GameContext context, SpaceStation station) = NewContext(new Supplies(Food: 20));
    var ship = new PirateShip("Тест", 30, context);
    ship.Execute(ship.GetActions()[0]);
    Check.True(!station.Defense.IsActive, "щит опущен");
    Check.Equal(12, station.Stock.Food, "провизия");
    Check.Equal(70, station.Modules[0].Durability, "прочность отсека");
    Check.True(ship.HasLeft, "пираты улетели");
});
runner.Run("Пираты: щит с охранником выдерживает атаку", () =>
{
    (GameContext context, SpaceStation station) = NewContext(new Supplies(Food: 20, Energy: 5));
    var ship = new PirateShip("Тест", DefenseModule.ShieldStrength + DefenseModule.GuardBonus, context);
    ship.Execute(ship.GetActions()[0]);
    Check.Equal(new Supplies(Food: 20), station.Stock, "потрачена только энергия");
    Check.True(station.Modules.All(module => module.Durability == BaseModule.MaxDurability), "отсеки целы");
});
runner.Run("Торговец: без нужных припасов обмен недоступен", () =>
{
    (GameContext context, _) = NewContext(new Supplies(Food: 5));
    var offer = new TradeOffer(new Supplies(Parts: 1), new Supplies(Energy: 9));
    var ship = new TraderShip("Тест", new[] { offer }, context);
    ShipAction trade = ship.GetActions()[0];
    Check.True(!trade.IsAvailable, "обмен недоступен");
    Check.Throws<StationException>(() => ship.Execute(trade), "обмен в обход интерфейса");
});
runner.Run("Торговец: предложение действует один раз", () =>
{
    (GameContext context, SpaceStation station) = NewContext(new Supplies(Parts: 10));
    var offer = new TradeOffer(new Supplies(Parts: 4), new Supplies(Energy: 9));
    var ship = new TraderShip("Тест", new[] { offer }, context);
    ship.Execute(ship.GetActions()[0]);
    Check.Equal(new Supplies(Parts: 6, Energy: 9), station.Stock, "запас после обмена");
    Check.True(ship.HasLeft, "предложений больше нет");
});
runner.Run("Спасатели: эвакуация только при нужном запасе энергии", () =>
{
    (GameContext context, SpaceStation station) = NewContext(new Supplies(Energy: 24));
    var ship = new RescueShuttle("Тест", 25, context);
    Check.True(!ship.GetActions()[0].IsAvailable, "24 из 25");
    station.Receive(new Supplies(Energy: 1));
    ship.Execute(ship.GetActions()[0]);
    Check.True(station.IsEvacuated, "эвакуация");
    Check.Equal(0, station.Stock.Energy, "энергия передана");
});

Console.WriteLine("Партия");
runner.Run("Ранение и лечение: «Ранен» → медотсек → «Здоров», минус единица медикаментов", () =>
{
    GameSession session = NewSession();
    Survivor patient = session.Station.Crew[2];
    patient.Wound(30);
    int medicine = session.Station.Stock.Medicine;
    session.Assign(patient, new Treatment());
    session.EndDay();
    Check.Equal(Status.Healthy, patient.Status, "статус");
    Check.Equal(medicine - 1, session.Station.Stock.Medicine, "медикаменты");
});
runner.Run("Экспедиция возвращается к концу суток с добычей", () =>
{
    GameSession session = NewSession(new FixedRandom(alwaysMax: true)); // Chance при максимуме не срабатывает
    int parts = session.Station.Stock.Parts;
    session.Assign(session.Station.Crew[0], new GoOutside(Zone.All[0]));
    session.EndDay();
    Check.Equal(parts + Zone.All[0].MaxLoot.Parts, session.Station.Stock.Parts, "детали");
    Check.True(session.Station.Crew[0].Assignment is Rest, "задание снято");
});
runner.Run("Гибель экипажа — поражение, после него ходить нельзя", () =>
{
    GameSession session = NewSession();
    foreach (Survivor survivor in session.Station.Crew)
    {
        survivor.LoseHealth(1000);
    }

    session.EndDay();
    Check.Equal(Outcome.CrewDead, session.Outcome, "исход");
    Check.Throws<StationException>(session.EndDay, "ход после конца партии");
});
runner.Run("Разрушение всех отсеков — поражение", () =>
{
    GameSession session = NewSession();
    foreach (BaseModule module in session.Station.Modules)
    {
        module.TakeDamage(1000);
    }

    session.EndDay();
    Check.Equal(Outcome.StationLost, session.Outcome, "исход");
});
runner.Run("Сохранение и загрузка: партия продолжается точно так же", () =>
{
    string folder = Path.Combine(Path.GetTempPath(), "space-station-tests-" + Guid.NewGuid());
    try
    {
        var random = new GameRandom(77);
        GameSession original = GameSession.Start(Difficulty.All[1], random, new Journal());
        Play(original, days: 5);

        var storage = new GameStorage(folder);
        storage.Save(SaveMapper.ToData(original, random));
        (GameSession restored, _) = SaveMapper.FromData(storage.Load(), new Journal());

        Play(original, days: 100);
        Play(restored, days: 100);
        Check.Equal(original.Day, restored.Day, "сутки");
        Check.Equal(original.Outcome, restored.Outcome, "исход");
        Check.Equal(original.Station.Stock, restored.Station.Stock, "припасы");
        Check.Equal(original.Journal.Entries.Count, restored.Journal.Entries.Count, "записей в журнале");

        // Отсек разрушили, пока в нём работали: сохранение всё равно открывается
        GameSession damaged = NewSession();
        damaged.Assign(damaged.Station.Crew[0], new WorkIn(damaged.Station.LifeSupport));
        damaged.Station.LifeSupport.TakeDamage(1000);
        storage.Save(SaveMapper.ToData(damaged, random));
        (GameSession reopened, _) = SaveMapper.FromData(storage.Load(), new Journal());
        Check.True(reopened.Station.Crew[0].Assignment is Rest, "работник разрушенного отсека свободен");
    }
    finally
    {
        Directory.Delete(folder, recursive: true);
    }
});
runner.Run("Повреждённое сохранение — понятная ошибка, а не сбой", () =>
{
    string folder = Path.Combine(Path.GetTempPath(), "space-station-tests-" + Guid.NewGuid());
    try
    {
        var storage = new GameStorage(folder);
        foreach (string text in new[] { "{ это не JSON", "{}", "null" })
        {
            File.WriteAllText(Path.Combine(folder, "save.json"), text);
            Check.Throws<StationException>(() => storage.Load(), text);
        }
    }
    finally
    {
        Directory.Delete(folder, recursive: true);
    }
});

Console.WriteLine("Баланс: по 500 партий компьютерного игрока");
foreach (Difficulty difficulty in Difficulty.All)
{
    runner.Run($"Сложность «{difficulty.Name}»: правила не нарушаются, партии заканчиваются", () =>
    {
        const int games = 500;
        int wins = 0;
        int days = 0;
        int saved = 0;
        for (int seed = 1; seed <= games; seed++)
        {
            GameSession session = GameSession.Start(difficulty, new GameRandom((ulong)seed), new Journal());
            Play(session, days: 200);
            Check.True(session.Phase == Phase.Finished, $"партия {seed} закончилась");
            wins += session.Outcome == Outcome.Evacuated ? 1 : 0;
            days += session.Day;
            saved += session.Outcome == Outcome.Evacuated ? session.Station.Alive.Count() : 0;
        }

        Console.WriteLine($"           эвакуаций {wins * 100.0 / games:F0}%, в среднем {days / (double)games:F1} сут., выживших при победе {saved / (double)Math.Max(1, wins):F1} из 5");
        Check.True(wins > 0, "победить можно");
    });
}

runner.PrintSummary();
return runner.AllPassed ? 0 : 1;

static SpaceStation NewStation(Supplies? stock = null) =>
    new("Тест", StationFactory.CreateModules(), StationFactory.Create(Difficulty.All[1]).Crew,
        stock ?? new Supplies(30, 30, 9, 15, 3));

static (GameContext Context, SpaceStation Station) NewContext(Supplies stock)
{
    SpaceStation station = NewStation(stock);
    return (new GameContext(station, new FixedRandom(alwaysMax: false), new Journal()), station);
}

static GameSession NewSession(IRandomSource? random = null) =>
    GameSession.Start(Difficulty.All[1], random ?? new FixedRandom(alwaysMax: true), new Journal());

// Компьютер играет не больше days суток; на каждом шаге проверяются правила
static void Play(GameSession session, int days)
{
    var player = new AutoPlayer(session);
    int lastDay = session.Day + days;
    while (session.Phase != Phase.Finished && (session.Day < lastDay || session.Phase == Phase.ShipVisit))
    {
        if (session.Phase == Phase.ShipVisit)
        {
            session.ChooseShipAction(player.ChooseShipAction());
        }
        else
        {
            player.PlanDay();
            session.EndDay();
        }

        SpaceStation station = session.Station;
        Check.True(station.Crew.All(survivor => survivor.Health <= survivor.MaxHealth), "здоровье не выше максимума");
        Check.True(station.Crew.All(survivor => survivor.IsAlive == survivor.Health > 0), "статус согласован со здоровьем");
        Check.True(station.Stock.Covers(default), "припасы не отрицательные");
        Check.True(station.Crew.Count(survivor => survivor.Assignment is not Rest) <= station.Alive.Count(),
            "занятых не больше, чем живых");
    }
}
