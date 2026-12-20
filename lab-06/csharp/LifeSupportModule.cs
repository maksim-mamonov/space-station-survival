namespace SpaceStationLab;

/// <summary>
/// Модуль жизнеобеспечения является отсеком станции и выполняет контракт IActivatable.
/// Класс наследуется от одного класса и реализует интерфейс.
/// Расходует кислород через подключенный внешний баллон.
/// </summary>
public class LifeSupportModule : BaseModule, IActivatable
{
    public const int LifeSupportEnergyUsage = 3;

    // Агрегация: баллон создается снаружи и передается готовым.
    // При копировании модуля копируется только ссылка — баллон общий.
    private OxygenTank? _oxygenTank;

    /// <summary>this(...) — вызов другого конструктора этого же класса.</summary>
    public LifeSupportModule() : this("Безымянный отсек", new PowerCircuit("РЕЗЕРВ", 10))
    {
        Console.WriteLine("[LifeSupportModule] Конструктор по умолчанию");
    }

    /// <summary>base(...) — сначала создаётся базовая часть.</summary>
    public LifeSupportModule(string name, PowerCircuit circuit) : base(name, circuit)
    {
        Console.WriteLine($"[LifeSupportModule] Конструктор с параметрами: {Name}");
    }

    /// <summary>Конструктор копирования: базовая часть копируется глубоко, баллон остаётся общим.</summary>
    public LifeSupportModule(LifeSupportModule other) : base(other)
    {
        IsActive = other.IsActive;
        _oxygenTank = other._oxygenTank;
        Console.WriteLine($"[LifeSupportModule] Конструктор копирования: {Name}");
    }

    public bool IsActive { get; private set; }

    public string SystemName => $"жизнеобеспечение «{Name}»";

    public int ActivationCost => LifeSupportEnergyUsage;

    public bool HasOxygenTank => _oxygenTank is not null;

    public override int EnergyUsage => LifeSupportEnergyUsage;

    public override BaseModule Clone() => new LifeSupportModule(this);

    /// <summary>Дополняет описание базового класса.</summary>
    public override string Describe()
    {
        string state = IsActive ? "включён" : "выключен";
        string tank = _oxygenTank is null
            ? "не подключён"
            : $"{_oxygenTank.OxygenLevel}% из {_oxygenTank.Capacity}";
        return $"{base.Describe()}, {state}, баллон: {tank}";
    }

    public void ConnectOxygenTank(OxygenTank tank)
    {
        _oxygenTank = tank;
        Console.WriteLine($"[LifeSupportModule] К модулю \"{Name}\" подключен кислородный баллон.");
    }

    /// <summary>
    /// Запускает модуль. Правила: разрушенный отсек не работает;
    /// нельзя запустить модуль без подключенного баллона.
    /// </summary>
    public void StartModule()
    {
        EnsureOperational("Запуск модуля");

        if (_oxygenTank is null)
        {
            throw new StationException($"запуск «{Name}» невозможен: не подключён кислородный баллон");
        }

        IsActive = true;
        Console.WriteLine($"[LifeSupportModule] Модуль \"{Name}\" запущен и функционирует.");
    }

    /// <summary>Все проверки — до изменений: при исключении ни энергия, ни модуль не меняются.</summary>
    public void Activate(ref int stationEnergy)
    {
        EnsureOperational("Включение жизнеобеспечения");
        if (stationEnergy < ActivationCost)
        {
            throw new NotEnoughResourceException("энергия", ActivationCost, stationEnergy);
        }

        StartModule();
        stationEnergy -= ActivationCost;
        Console.WriteLine($"[LifeSupportModule] Списано {ActivationCost} ед. энергии, осталось {stationEnergy}");
    }

    public void Deactivate()
    {
        IsActive = false;
        Console.WriteLine($"[LifeSupportModule] Модуль \"{Name}\" выключен");
    }

    public void ConsumeModuleOxygen(double amount)
    {
        if (!IsActive)
        {
            throw new StationException($"нельзя расходовать кислород: модуль «{Name}» выключен");
        }

        EnsureOperational("Расход кислорода");
        if (_oxygenTank is null)
        {
            throw new StationException($"у модуля «{Name}» нет баллона");
        }

        Console.WriteLine($"[LifeSupportModule] \"{Name}\": команда баллону на расход {amount}%");
        _oxygenTank.ConsumeOxygen(amount); // нехватка кислорода пролетает дальше
    }
}
