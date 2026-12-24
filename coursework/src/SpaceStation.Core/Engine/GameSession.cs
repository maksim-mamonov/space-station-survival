namespace SpaceStationSurvival;

public enum Phase
{
    /// <summary>У станции корабль, ждём решения игрока.</summary>
    ShipVisit,

    /// <summary>Игрок распределяет экипаж.</summary>
    Planning,

    /// <summary>Партия окончена.</summary>
    Finished,
}

public enum Outcome
{
    InProgress,
    Evacuated,
    CrewDead,
    StationLost,
}

/// <summary>
/// Партия: ведёт суточный цикл и следит за концом игры.
/// Ничего не знает о консоли: игрок действует через методы, а узнаёт новости из журнала.
/// </summary>
public class GameSession
{
    private const int OxygenShortageDamage = 30;
    private const int FoodShortageDamage = 15;
    private const int UntreatedWoundDamage = 10;
    private const int RestHealing = 6;
    private const int MinWear = 1;
    private const int MaxWear = 5;
    private const int ShipChance = 38;
    private const int PirateShare = 50;
    private const int FirstShipDay = 3;
    private const int PirateGrowthDays = 2;
    private const int PointsPerDay = 10;
    private const int PointsPerSurvivor = 200;
    private const int SpeedBonusDays = 30;

    private static readonly GameEvent[] Events =
    {
        new MeteorShower(), new Explosion(), new Illness(), new OxygenLeak(), new SolarFlare(), new DriftingCache(), new QuietNight(),
    };

    private static readonly string[] PirateNames = { "Чёрная комета", "Ржавый клык", "Пустотный волк" };
    private static readonly string[] TraderNames = { "Меркурий", "Старый Боб", "Караван-7" };

    private readonly IRandomSource _random;
    private readonly GameContext _context;

    public GameSession(SpaceStation station, Difficulty difficulty, IRandomSource random, Journal journal)
    {
        Station = station;
        Difficulty = difficulty;
        Journal = journal;
        _random = random;
        _context = new GameContext(station, random, journal);
        NextRescueDay = difficulty.RescueDay;
    }

    public SpaceStation Station { get; }

    public Difficulty Difficulty { get; }

    public Journal Journal { get; }

    public int Day { get; private set; }

    public Phase Phase { get; private set; } = Phase.Planning;

    public Outcome Outcome { get; private set; } = Outcome.InProgress;

    public Ship? Ship { get; private set; }

    /// <summary>Сутки, в которые прилетит спасательный челнок.</summary>
    public int NextRescueDay { get; private set; }

    /// <summary>
    /// Очки. Победа: выжившие важнее всего, затем быстрота и остаток припасов.
    /// Поражение: сколько суток удалось продержаться.
    /// </summary>
    public int Score
    {
        get
        {
            if (Outcome != Outcome.Evacuated)
            {
                return Day * PointsPerDay;
            }

            int speedBonus = Math.Max(0, SpeedBonusDays - Day) * PointsPerDay;

            Supplies stock = Station.Stock;
            int leftovers = stock.Oxygen + stock.Food + stock.Parts + stock.Energy + stock.Medicine;
            return Station.Alive.Count() * PointsPerSurvivor + speedBonus + leftovers;
        }
    }

    public static GameSession Start(Difficulty difficulty, IRandomSource random, Journal journal)
    {
        var session = new GameSession(StationFactory.Create(difficulty), difficulty, random, journal);
        journal.CurrentDay = 1;
        journal.Info($"Станция «{session.Station.Name}» пережила аварию. " +
            $"Спасательный челнок обещают на сутки {difficulty.RescueDay}, для стыковки понадобится {difficulty.RescueEnergy} энергии.");
        session.Day = 1; // первые сутки — без происшествий, чтобы игрок осмотрелся
        return session;
    }

    /// <summary>Задания, которые можно предложить выжившему, вместе с причинами запрета.</summary>
    public IReadOnlyList<(Assignment Assignment, string? BlockReason)> GetAssignments(Survivor survivor)
    {
        IEnumerable<Assignment> options = new Assignment[] { new Rest(), new Treatment() }
            .Concat(Station.Modules.Where(module => module.AcceptsWorkers).Select(module => new WorkIn(module)))
            .Concat(Station.Modules.Order().Where(module => module.Durability < BaseModule.MaxDurability)
                .Select(module => new RepairOf(module)))
            .Concat(Zone.All.Select(zone => new GoOutside(zone)));
        return options.Select(option => (option, Station.WhyCannotAssign(survivor, option))).ToList();
    }

    public void Assign(Survivor survivor, Assignment assignment)
    {
        EnsurePhase(Phase.Planning);
        Station.Assign(survivor, assignment);
    }

    public void SetRation(IRationPolicy policy)
    {
        EnsurePhase(Phase.Planning);
        Station.RationPolicy = policy;
        Journal.Info($"Правило пайка: {policy.Name}.");
    }

    public void ToggleLifeSupport()
    {
        EnsurePhase(Phase.Planning);
        if (Station.LifeSupport.IsActive)
        {
            Station.LifeSupport.Deactivate();
        }
        else
        {
            Station.LifeSupport.Activate(Station);
        }
    }

    public void ChooseShipAction(ShipAction action)
    {
        EnsurePhase(Phase.ShipVisit);
        Ship!.Execute(action);
        if (Ship.HasLeft)
        {
            Ship = null;
            Phase = Phase.Planning;
        }

        CheckOutcome();
    }

    /// <summary>Завершить сутки и, если партия не окончена, начать следующие.</summary>
    public void EndDay()
    {
        EnsurePhase(Phase.Planning);

        RunExpeditions();
        RunModules();
        RunRepairs();
        RunTreatment();
        RunRest();
        RunWear();
        PrepareNextDay();

        CheckOutcome();
        if (Phase != Phase.Finished)
        {
            StartDay();
        }
    }

    /// <summary>Восстановление из сохранения: партия всегда сохраняется в фазе планирования.</summary>
    internal void RestoreProgress(int day, int nextRescueDay)
    {
        Day = day;
        NextRescueDay = nextRescueDay;
        Journal.CurrentDay = day;
    }

    private void StartDay()
    {
        Day++;
        Journal.CurrentDay = Day;
        ConsumeRation();
        RollEvent();
        CheckOutcome();
        if (Phase != Phase.Finished)
        {
            MeetShip();
        }
    }

    private void ConsumeRation()
    {
        Supplies need = Station.DailyUsage;
        Supplies taken = Station.TakeUpTo(need);
        Journal.Info($"Паёк экипажа: {taken}.");

        int damage = Station.RationPolicy.HealthPenalty;
        if (taken.Oxygen < need.Oxygen)
        {
            damage += OxygenShortageDamage;
            Journal.Danger("Кислорода не хватает на всех!");
        }

        if (taken.Food < need.Food)
        {
            damage += FoodShortageDamage;
            Journal.Danger("Провизии не хватает на всех!");
        }

        if (damage > 0)
        {
            HurtEveryone(damage, "гибель от лишений");
        }
    }

    private void RollEvent()
    {
        int roll = _random.Next(1, 100);
        bool isBad = roll <= Difficulty.BadEventChance;
        if (!isBad && roll > Difficulty.BadEventChance + Difficulty.GoodEventChance)
        {
            return; // ничего не случилось
        }

        List<GameEvent> candidates = Events.Where(item => item.IsBad == isBad && item.CanHappen(Station)).ToList();
        if (candidates.Count > 0)
        {
            PickByWeight(candidates).Apply(_context);
        }
    }

    private GameEvent PickByWeight(List<GameEvent> candidates)
    {
        int roll = _random.Next(1, candidates.Sum(item => item.Weight));
        foreach (GameEvent candidate in candidates)
        {
            roll -= candidate.Weight;
            if (roll <= 0)
            {
                return candidate;
            }
        }

        return candidates[^1];
    }

    private void MeetShip()
    {
        if (Day >= NextRescueDay)
        {
            NextRescueDay = Day + _random.Next(2, 4); // если откажутся, челнок вернётся
            Ship = new RescueShuttle("Надежда", Difficulty.RescueEnergy, _context);
        }
        else if (Day >= FirstShipDay && _random.Chance(ShipChance))
        {
            Ship = _random.Chance(PirateShare)
                ? new PirateShip(_random.Pick(PirateNames),
                    Difficulty.PirateStrength + Day / PirateGrowthDays + _random.Next(-5, 5), _context)
                : new TraderShip(_random.Pick(TraderNames), TraderShip.RollOffers(_random), _context);
        }

        if (Ship is not null)
        {
            Phase = Phase.ShipVisit;
            Journal.Warning($"На радаре {Ship.Kind} «{Ship.CallSign}».");
        }
    }

    private void RunExpeditions()
    {
        List<Expedition> expeditions = Station.Alive
            .Where(survivor => survivor.Assignment is GoOutside)
            .Select(survivor => new Expedition(survivor, ((GoOutside)survivor.Assignment).Zone))
            .ToList();
        foreach (Expedition expedition in expeditions)
        {
            Station.Receive(expedition.Run(_random, Journal));
        }
    }

    private void RunModules()
    {
        foreach (BaseModule module in Station.Modules.Where(module => module.IsRunning))
        {
            var energy = new Supplies(Energy: module.EnergyUsage);
            if (!Station.Stock.Covers(energy))
            {
                Journal.Danger($"Отсек «{module.Name}» обесточен и сегодня не работал.");
                continue;
            }

            Station.Spend(energy);
            Supplies output = module.DailyOutput(Station.WorkersOf(module));
            if (!output.IsEmpty)
            {
                Station.Receive(output);
                Journal.Info($"{module.Name}, выработка: {output}.");
            }
        }
    }

    private void RunRepairs()
    {
        foreach (Survivor worker in Station.Alive.Where(survivor => survivor.IsHealthy).ToList())
        {
            // Отсек мог починить кто-то до него — тогда детали не тратятся
            if (worker.Assignment is not RepairOf { Module: { Durability: < BaseModule.MaxDurability } module })
            {
                continue;
            }

            Station.Spend(SpaceStation.CostOf(worker.Assignment));
            module.Repair(worker);
            Journal.Good($"{worker.Name} чинит отсек «{module.Name}»: прочность {module.Durability}%" +
                (module.IsDestroyed ? ", заработает после полного восстановления." : "."));
        }
    }

    private void RunTreatment()
    {
        // Врач лечит других: себе самому навык не помогает, ведь раненый он не IsHealthy
        bool hasDoctor = Station.HasSkilled(Profession.Doctor);
        foreach (Survivor patient in Station.Alive.Where(survivor => survivor.Assignment is Treatment).ToList())
        {
            Station.Spend(MedicalModule.TreatmentCost);
            Station.Medical.Treat(patient, hasDoctor);
            Journal.Good($"{patient.Name}: лечение окончено, здоровье {patient.Health}.");
        }
    }

    private void RunRest()
    {
        foreach (Survivor survivor in Station.Alive.ToList())
        {
            if (!survivor.IsHealthy)
            {
                survivor.LoseHealth(UntreatedWoundDamage);
                Journal.Warning(survivor.IsAlive
                    ? $"{survivor.Name}: рана не залечена, здоровье {survivor.Health}."
                    : $"{survivor.Name}: смерть от ран.");
            }
            else if (survivor.Assignment is Rest)
            {
                survivor.Heal(RestHealing);
            }
        }
    }

    private void RunWear()
    {
        foreach (BaseModule module in Station.Modules.Where(module => !module.IsDestroyed))
        {
            module.TakeDamage(_random.Next(MinWear, MaxWear));
            if (module.IsDestroyed)
            {
                Journal.Danger($"Отсек «{module.Name}» разрушился от износа.");
            }
        }

        Station.Receive(default); // если склад разрушен, лишнее пропадает
    }

    private void PrepareNextDay()
    {
        Station.Defense.Deactivate();
        foreach (Survivor survivor in Station.Alive)
        {
            // Постоянная работа сохраняется, разовые задания сбрасываются
            if (survivor.Assignment is not WorkIn { Module.IsDestroyed: false })
            {
                survivor.Assignment = new Rest();
            }
        }
    }

    private void HurtEveryone(int damage, string deathReason)
    {
        foreach (Survivor survivor in Station.Alive.ToList())
        {
            survivor.LoseHealth(damage);
            if (!survivor.IsAlive)
            {
                Journal.Danger($"{survivor.Name}: {deathReason}.");
            }
        }
    }

    private void CheckOutcome()
    {
        Outcome = Station switch
        {
            { IsEvacuated: true } => Outcome.Evacuated,
            { IsCrewDead: true } => Outcome.CrewDead,
            { IsLost: true } => Outcome.StationLost,
            _ => Outcome.InProgress,
        };

        if (Outcome != Outcome.InProgress)
        {
            Phase = Phase.Finished;
            Ship = null;
        }
    }

    private void EnsurePhase(Phase expected)
    {
        if (Phase != expected)
        {
            throw new StationException(Phase switch
            {
                Phase.ShipVisit => "сначала ответьте кораблю",
                Phase.Finished => "партия окончена",
                _ => "у станции нет корабля",
            });
        }
    }
}
