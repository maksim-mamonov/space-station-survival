namespace SpaceStationSurvival;

/// <summary>
/// Космическая станция: отсеки (композиция), экипаж и общий реестр припасов.
/// Следит за правилами, которые касаются нескольких объектов сразу.
/// </summary>
public class SpaceStation
{
    private readonly List<BaseModule> _modules;
    private readonly List<Survivor> _crew;
    private IRationPolicy _rationPolicy = new NormalRation();

    public SpaceStation(string name, IEnumerable<BaseModule> modules, IEnumerable<Survivor> crew, Supplies stock)
    {
        Name = name;
        _modules = modules.ToList();
        _crew = crew.ToList();
        Stock = stock;

        LifeSupport = FindModule<LifeSupportModule>();
        Medical = FindModule<MedicalModule>();
        Defense = FindModule<DefenseModule>();
        Storage = FindModule<StorageModule>();
    }

    public string Name { get; }

    public IReadOnlyList<BaseModule> Modules => _modules;

    public IReadOnlyList<Survivor> Crew => _crew;

    public IEnumerable<Survivor> Alive => _crew.Where(survivor => survivor.IsAlive);

    public LifeSupportModule LifeSupport { get; }

    public MedicalModule Medical { get; }

    public DefenseModule Defense { get; }

    public StorageModule Storage { get; }

    public Supplies Stock { get; private set; }

    public bool IsEvacuated { get; private set; }

    public bool IsCrewDead => !Alive.Any();

    public bool IsLost => _modules.All(module => module.IsDestroyed);

    public Supplies DailyUsage => RationPolicy.DailyUsage(Alive.Count());

    public IRationPolicy RationPolicy
    {
        get => _rationPolicy;
        set => _rationPolicy = value ?? throw new ArgumentNullException(nameof(value));
    }

    /// <summary>Лишнее не помещается на склад и пропадает.</summary>
    public void Receive(Supplies supplies) => Stock = (Stock + supplies).LimitedTo(Storage.Capacity);

    /// <summary>Нехватка — <see cref="NotEnoughResourceException"/>, запас при этом не меняется.</summary>
    public void Spend(Supplies supplies) => Stock -= supplies;

    /// <summary>Забрать сколько есть, но не больше требуемого.</summary>
    /// <returns>Сколько удалось забрать.</returns>
    public Supplies TakeUpTo(Supplies wanted)
    {
        var taken = new Supplies(
            Math.Min(Stock.Oxygen, wanted.Oxygen), Math.Min(Stock.Food, wanted.Food),
            Math.Min(Stock.Parts, wanted.Parts), Math.Min(Stock.Energy, wanted.Energy),
            Math.Min(Stock.Medicine, wanted.Medicine));
        Stock -= taken;
        return taken;
    }

    public bool HasSkilled(Profession profession) => _crew.Any(survivor => survivor.HasSkill(profession));

    public List<Survivor> WorkersOf(BaseModule module) =>
        Alive.Where(survivor => survivor.Assignment is WorkIn work && work.Module == module).ToList();

    /// <summary>Почему задание выдать нельзя; null — можно.</summary>
    public string? WhyCannotAssign(Survivor survivor, Assignment assignment)
    {
        if (!survivor.IsAlive)
        {
            return "выживший погиб";
        }

        // Ресурсы, уже обещанные другим: свой прежний заказ при замене задания не считается
        Supplies promised = _crew.Where(other => other != survivor)
            .Aggregate(new Supplies(), (sum, other) => sum + CostOf(other.Assignment));

        return assignment switch
        {
            Rest => null,
            WorkIn { Module.AcceptsWorkers: false } => "здесь работать не нужно",
            WorkIn { Module.IsDestroyed: true } => "отсек разрушен",
            WorkIn => null,
            RepairOf when !survivor.IsHealthy => "раненый не может ремонтировать",
            RepairOf { Module: { Durability: BaseModule.MaxDurability } } => "отсек цел",
            RepairOf when !Stock.Covers(promised + CostOf(assignment)) => $"нужно {BaseModule.RepairCost} детали",
            RepairOf => null,
            Treatment when survivor.IsHealthy => "лечение не требуется",
            Treatment when Medical.IsDestroyed => "медотсек разрушен",
            Treatment when !Stock.Covers(promised + CostOf(assignment)) => "нет медикаментов",
            Treatment => null,
            GoOutside when !survivor.IsHealthy => "раненых в экспедицию не отправляют",
            GoOutside => null,
            _ => throw new ArgumentOutOfRangeException(nameof(assignment)),
        };
    }

    public void Assign(Survivor survivor, Assignment assignment)
    {
        if (WhyCannotAssign(survivor, assignment) is { } reason)
        {
            throw new StationException($"{survivor.Name}: {reason}");
        }

        survivor.Assignment = assignment;
    }

    public void Evacuate() => IsEvacuated = true;

    /// <summary>Сколько припасов потребует задание в конце суток.</summary>
    internal static Supplies CostOf(Assignment assignment) => assignment switch
    {
        RepairOf => new Supplies(Parts: BaseModule.RepairCost),
        Treatment => MedicalModule.TreatmentCost,
        _ => default,
    };

    private T FindModule<T>() where T : BaseModule =>
        _modules.OfType<T>().FirstOrDefault()
        ?? throw new ArgumentException($"SpaceStation: на станции нет отсека {typeof(T).Name}");
}
