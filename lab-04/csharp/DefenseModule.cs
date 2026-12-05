namespace SpaceStationLab;

/// <summary>
/// Защитный отсек является отсеком станции.
/// sealed: у защитного отсека нет разновидностей, наследоваться от него незачем.
/// </summary>
public sealed class DefenseModule : BaseModule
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
        string state = IsDestroyed ? "РАЗРУШЕН" : "готов к бою";
        return $"ЗАЩИТА {Header()} — щит {ShieldStrength} ед., {state}";
    }

    /// <summary>Сценарий «атака пиратов»: щит поднимается, только если хватает энергии.</summary>
    public bool Activate(ref int stationEnergy)
    {
        if (!EnsureOperational("Подъём щита"))
        {
            return false;
        }

        if (stationEnergy < EnergyUsage)
        {
            Console.WriteLine(
                $"[DefenseModule Error] Активация защиты провалилась: нужно {EnergyUsage} ед. энергии, в наличии {stationEnergy}");
            return false;
        }

        stationEnergy -= EnergyUsage;
        Console.WriteLine(
            $"[DefenseModule] Щит \"{Name}\" поднят ({ShieldStrength} ед.). Осталось энергии: {stationEnergy}");
        return true;
    }
}
