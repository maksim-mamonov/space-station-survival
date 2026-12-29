namespace SpaceStationLab;

/// <summary>
/// Защитный отсек является отсеком станции.
/// sealed: у защитного отсека нет разновидностей, наследоваться от него незачем.
/// Наследует BaseModule и реализует IActivatable.
/// </summary>
public sealed class DefenseModule : BaseModule, IActivatable
{
    public const int DefenseEnergyUsage = 5;

    public DefenseModule(string name, PowerCircuit circuit, int shieldStrength) : base(name, circuit)
    {
        ShieldStrength = shieldStrength;
        Console.WriteLine($"[DefenseModule] Конструктор с параметрами: {Name}, щит {ShieldStrength}");
    }

    public DefenseModule(DefenseModule other) : base(other)
    {
        ShieldStrength = other.ShieldStrength;
        Console.WriteLine($"[DefenseModule] Конструктор копирования: {Name}");
    }

    public int ShieldStrength { get; }

    public bool IsActive { get; private set; }

    public string SystemName => $"щит «{Name}»";

    public int ActivationCost => DefenseEnergyUsage;

    /// <summary>
    /// Раннее связывание: new скрывает невиртуальный BaseModule.Kind(), а не переопределяет его.
    /// Через ссылку на BaseModule вызовется версия базового класса.
    /// </summary>
    public new string Kind() => "защитный отсек";

    public override int EnergyUsage => DefenseEnergyUsage;

    public override BaseModule Clone() => new DefenseModule(this);

    /// <summary>
    /// Глубокая копия через MemberwiseClone: сначала поверхностная копия,
    /// затем общий энергоконтур заменяется собственным.
    /// </summary>
    public DefenseModule DeepCopy()
    {
        var copy = (DefenseModule)MemberwiseClone();
        copy.Circuit = new PowerCircuit(Circuit);
        return copy;
    }

    /// <summary>Полностью заменяет описание базового класса (без base.Describe()).</summary>
    public override string Describe()
    {
        string state = IsDestroyed ? "РАЗРУШЕН" : IsActive ? "щит поднят" : "готов к бою";
        return $"ЗАЩИТА {Header()} — щит {ShieldStrength} ед., {state}";
    }

    /// <summary>
    /// Сценарий «атака пиратов»: щит поднимается, только если хватает энергии,
    /// иначе <see cref="NotEnoughResourceException"/>.
    /// </summary>
    public void Activate(ref int stationEnergy)
    {
        EnsureOperational("Подъём щита");

        if (stationEnergy < ActivationCost)
        {
            throw new NotEnoughResourceException("энергия", ActivationCost, stationEnergy);
        }

        stationEnergy -= ActivationCost;
        IsActive = true;
        Console.WriteLine($"[DefenseModule] Щит \"{Name}\" поднят ({ShieldStrength} ед.). Осталось энергии: {stationEnergy}");
    }

    public void Deactivate()
    {
        IsActive = false;
        Console.WriteLine($"[DefenseModule] Щит \"{Name}\" опущен");
    }
}
