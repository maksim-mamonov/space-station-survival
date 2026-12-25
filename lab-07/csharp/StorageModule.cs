namespace SpaceStationLab;

/// <summary>
/// Склад деталей — пассивный отсек. Не реализует <see cref="IActivatable"/>:
/// включать его нечего, он просто хранит детали для ремонта.
/// </summary>
public sealed class StorageModule : BaseModule
{
    public const int StorageEnergyUsage = 1;

    public StorageModule(string name, PowerCircuit circuit, int capacity, int parts) : base(name, circuit)
    {
        if (capacity <= 0 || parts < 0 || parts > capacity)
        {
            throw new ArgumentException("StorageModule: неверная вместимость или число деталей");
        }

        Capacity = capacity;
        Parts = parts;
        Console.WriteLine($"[StorageModule] Конструктор с параметрами: {Name}, деталей {Parts} из {Capacity}");
    }

    private StorageModule(StorageModule other) : base(other)
    {
        Capacity = other.Capacity;
        Parts = other.Parts;
    }

    public int Capacity { get; }

    public int Parts { get; private set; }

    public override int EnergyUsage => StorageEnergyUsage;

    public override BaseModule Clone() => new StorageModule(this);

    public override string Describe() => $"{base.Describe()}, деталей {Parts} из {Capacity}";

    /// <summary>Выдать детали. NotEnoughResourceException, если столько нет.</summary>
    public int TakeParts(int count)
    {
        EnsureOperational("Выдача деталей");
        if (count > Parts)
        {
            throw new NotEnoughResourceException("детали", count, Parts);
        }

        Parts -= count;
        Console.WriteLine($"[StorageModule] Со склада \"{Name}\" выдано деталей: {count}, осталось {Parts}");
        return count;
    }
}
