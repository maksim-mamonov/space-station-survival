namespace SpaceStationLab;

/// <summary>
/// Космическая станция: координирует работу систем и сама создает свой модуль жизнеобеспечения.
/// Суточный расход считает объект поведения — правило пайка.
/// </summary>
public class SpaceStation
{
    // Композиция: модуль создается в конструкторе станции и наружу не отдается.
    private readonly LifeSupportModule _lifeSupport;

    private IRationPolicy _rationPolicy;

    /// <summary>Статическое конфигурирование: правило пайка задаётся при создании.</summary>
    public SpaceStation(string name, string moduleName, int crew, int food, IRationPolicy rationPolicy)
    {
        Name = name;
        Crew = crew;
        Food = food;
        _rationPolicy = rationPolicy ?? throw new ArgumentNullException(nameof(rationPolicy));
        _lifeSupport = new LifeSupportModule(moduleName, new PowerCircuit("ГЛАВНЫЙ", 50));
        Console.WriteLine(
            $"[SpaceStation] Космическая станция \"{Name}\" построена. Экипаж: {Crew}, провизия: {Food}, паёк: {_rationPolicy.Name}");
    }

    public string Name { get; }

    public int Crew { get; }

    public int Food { get; private set; }

    public int Day { get; private set; }

    /// <summary>Динамическое конфигурирование: правило меняется во время игры.</summary>
    public IRationPolicy RationPolicy
    {
        get => _rationPolicy;
        set
        {
            _rationPolicy = value ?? throw new ArgumentNullException(nameof(value));
            Console.WriteLine($"[SpaceStation] Новое правило пайка: {_rationPolicy.Name}");
        }
    }

    /// <summary>
    /// Подключает внешний баллон к встроенному модулю. Станция делегирует вызов своей части,
    /// поэтому ссылка на модуль наружу не выдается.
    /// </summary>
    public void ConnectOxygenTank(OxygenTank tank) => _lifeSupport.ConnectOxygenTank(tank);

    public void ActivateStation()
    {
        Console.WriteLine($"[SpaceStation] Инициирован запуск систем станции \"{Name}\"...");
        _lifeSupport.StartModule();
    }

    /// <summary>Суточный расход по текущему правилу. NotEnoughResourceException, если запасов мало.</summary>
    public void RunDay()
    {
        double oxygen = _rationPolicy.OxygenPerDay(Crew);
        int food = _rationPolicy.FoodPerDay(Crew);
        Console.WriteLine(
            $"[SpaceStation] Сутки {Day + 1} ({_rationPolicy.Name}): нужно {oxygen}% кислорода и {food} ед. провизии на {Crew} чел.");

        // Сначала все проверки, потом изменения: при исключении станция остаётся как была
        if (food > Food)
        {
            throw new NotEnoughResourceException("провизия", food, Food);
        }

        _lifeSupport.ConsumeModuleOxygen(oxygen);
        Food -= food;
        Day++;
        Console.WriteLine($"[SpaceStation] Сутки {Day} прожиты. Провизии осталось: {Food}");
    }

    public override string ToString() => $"Станция \"{Name}\": {_lifeSupport}";
}
