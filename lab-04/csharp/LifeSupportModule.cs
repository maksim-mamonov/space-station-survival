namespace SpaceStationLab;

/// <summary>
/// Модуль жизнеобеспечения является отсеком станции. Расходует кислород
/// через подключенный внешний баллон.
/// </summary>
public class LifeSupportModule : BaseModule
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
        if (!EnsureOperational("Запуск модуля"))
        {
            IsActive = false;
            return;
        }

        if (_oxygenTank is null)
        {
            Console.WriteLine(
                $"[LifeSupportModule Error] Ошибка запуска \"{Name}\": Отсутствует подключенный кислородный баллон!");
            IsActive = false;
            return;
        }

        IsActive = true;
        Console.WriteLine($"[LifeSupportModule] Модуль \"{Name}\" запущен и функционирует.");
    }

    public void ConsumeModuleOxygen(double amount)
    {
        if (!IsActive)
        {
            Console.WriteLine($"[LifeSupportModule Error] Нельзя расходовать кислород: модуль \"{Name}\" выключен!");
            return;
        }

        if (!EnsureOperational("Расход кислорода") || _oxygenTank is null)
        {
            IsActive = false;
            return;
        }

        Console.WriteLine($"[LifeSupportModule] \"{Name}\": команда баллону на расход {amount}%");
        _oxygenTank.ConsumeOxygen(amount);
    }
}
