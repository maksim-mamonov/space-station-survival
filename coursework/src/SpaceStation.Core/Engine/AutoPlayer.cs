namespace SpaceStationSurvival;

/// <summary>
/// Компьютерный игрок для показательной партии и проверки баланса.
/// Пользуется только открытыми методами GameSession — теми же, что и человек.
/// </summary>
public class AutoPlayer
{
    private const int LowReserveDays = 4;
    private const int RepairThreshold = 55;

    private readonly GameSession _session;

    public AutoPlayer(GameSession session) => _session = session;

    private SpaceStation Station => _session.Station;

    private Supplies Stock => Station.Stock;

    public ShipAction ChooseShipAction()
    {
        IReadOnlyList<ShipAction> actions = _session.Ship!.GetActions();
        return _session.Ship switch
        {
            RescueShuttle => actions.First(action => action.IsAvailable),
            PirateShip pirates => ChoosePirateAction(pirates, actions),
            _ => ChooseTrade(actions),
        };
    }

    /// <summary>Раздать задания на сутки: сначала лечение и срочный ремонт, затем самое дефицитное.</summary>
    public void PlanDay()
    {
        IRationPolicy ration = IsStarving() ? new EmergencyRation() : new NormalRation();
        if (ration.Name != Station.RationPolicy.Name)
        {
            _session.SetRation(ration);
        }

        foreach (Survivor survivor in Station.Alive.ToList())
        {
            _session.Assign(survivor, new Rest());
        }

        foreach (Survivor survivor in Station.Alive.OrderBy(PlanningOrder).ToList())
        {
            Assignment choice = Wishes(survivor).First(wish => Station.WhyCannotAssign(survivor, wish) is null);
            _session.Assign(survivor, choice);
        }
    }

    private static int PlanningOrder(Survivor survivor) => survivor.Profession switch
    {
        Profession.Engineer => 0, // ремонт достаётся тому, кто чинит лучше
        Profession.Botanist => 1,
        Profession.Guard => 2,
        Profession.Pilot => 3,
        _ => 4,
    };

    private bool IsStarving()
    {
        int alive = Station.Alive.Count();
        return Stock.Food < alive * 2 || Stock.Oxygen < alive * 2;
    }

    private ShipAction ChoosePirateAction(PirateShip pirates, IReadOnlyList<ShipAction> actions)
    {
        bool canDefend = !Station.Defense.IsDestroyed && Stock.Energy >= Station.Defense.ActivationCost;
        if (canDefend || !actions[1].IsAvailable)
        {
            return actions[0];
        }

        return pirates.Strength > 20 ? actions[1] : actions[2];
    }

    private ShipAction ChooseTrade(IReadOnlyList<ShipAction> actions) =>
        // Меняться, только если после самого дорогого обмена останется запас
        actions.SkipLast(1).FirstOrDefault(action => action.IsAvailable && Stock.Food > 20 && Stock.Oxygen > 20)
        ?? actions[^1];

    /// <summary>Желания в порядке убывания важности; последнее — отдых — доступно всегда.</summary>
    private IEnumerable<Assignment> Wishes(Survivor survivor)
    {
        yield return new Treatment();

        if (!survivor.IsHealthy || survivor.Health < 35)
        {
            yield return new Rest();
        }

        // Одного ремонтника за раз хватает, детали берегутся
        if (survivor.Profession is Profession.Engineer or Profession.Doctor
            && !Station.Alive.Any(other => other.Assignment is RepairOf))
        {
            foreach (BaseModule module in Station.Modules.Order()
                .Where(module => module.IsDestroyed || module.Durability < RepairThreshold))
            {
                yield return new RepairOf(module);
            }
        }

        yield return MostNeeded(survivor);
        yield return new Rest();
    }

    private Assignment MostNeeded(Survivor survivor)
    {
        int alive = Station.Alive.Count();
        int planned = Station.Alive.Count(other => other.Assignment is GoOutside);
        int daysLeft = Math.Max(1, _session.NextRescueDay - _session.Day);

        // Меньше число — острее нужда
        var needs = new List<(double Urgency, Assignment Assignment)>
        {
            (Days(Stock.Oxygen + 5 * WorkersIn<LifeSupportModule>(), alive), WorkIn<LifeSupportModule>()),
            (Days(Stock.Food + 6 * WorkersIn<GreenhouseModule>(), alive), FoodJob(survivor)),
            (EnergyUrgency(daysLeft), survivor.Profession == Profession.Pilot && planned == 0
                ? new GoOutside(Zone.All[2])
                : WorkIn<ReactorModule>()),
            (Stock.Parts + 4 * planned < 6 ? 2.5 : 9, new GoOutside(Zone.All[0])),
        };
        return needs.MinBy(need => need.Urgency).Assignment;
    }

    private static double Days(int stock, int alive) => stock / (2.0 * alive);

    private double EnergyUrgency(int daysLeft)
    {
        int target = _session.Difficulty.RescueEnergy + 5;
        int planned = Stock.Energy + 5 * WorkersIn<ReactorModule>();
        return planned >= target ? 10 : LowReserveDays * (planned + daysLeft) / (double)target;
    }

    private Assignment FoodJob(Survivor survivor) =>
        survivor.Profession is Profession.Guard or Profession.Pilot && survivor.Health > 60
            ? new GoOutside(Zone.All[1])
            : WorkIn<GreenhouseModule>();

    private int WorkersIn<T>() where T : BaseModule => Station.WorkersOf(Find<T>()).Count;

    private Assignment WorkIn<T>() where T : BaseModule => new WorkIn(Find<T>());

    private T Find<T>() where T : BaseModule => Station.Modules.OfType<T>().First();
}
