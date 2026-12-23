namespace SpaceStationLab;

/// <summary>
/// Отсек станции — абстрактный базовый класс. Общее для всех отсеков: серийный номер,
/// имя, прочность и энергоконтур. Энергопотребление у каждого вида отсека своё.
/// </summary>
public abstract class BaseModule
{
    public const int MaxDurability = 100;
    public const int RepairCost = 3;
    public const int RepairAmount = 25;

    // Статическое поле: одно на все отсеки, последний выданный серийный номер
    private static int _lastSerial;

    /// <summary>Конструктор с параметрами. protected: создать отсек может только наследник.</summary>
    protected BaseModule(string name, PowerCircuit circuit)
    {
        Serial = NextSerial();
        Name = name;
        Durability = MaxDurability;
        Circuit = circuit;
        Console.WriteLine($"[BaseModule] Конструктор с параметрами: {Name} ({Serial})");
    }

    /// <summary>
    /// Конструктор копирования — глубокая копия: новый серийный номер
    /// и собственный энергоконтур, скопированный с оригинала.
    /// </summary>
    protected BaseModule(BaseModule other)
    {
        Serial = NextSerial();
        Name = other.Name;
        Durability = other.Durability;
        Circuit = new PowerCircuit(other.Circuit);
        Console.WriteLine(
            $"[BaseModule] Конструктор копирования: {Name} ({other.Serial} -> {Serial}), энергоконтур скопирован");
    }

    public string Serial { get; }

    public string Name { get; }

    /// <summary>Прочность в процентах. Меняется только через TakeDamage и Repair, которые проверяют правила.</summary>
    public int Durability { get; private set; }

    public bool IsDestroyed => Durability == 0;

    public string CircuitCode => Circuit.Code;

    /// <summary>Энергоконтур. Наследникам он нужен (DeepCopy заменяет его своим), остальному коду — нет.</summary>
    protected PowerCircuit Circuit { get; set; }

    /// <summary>Энергопотребление отсека за сутки — у каждого наследника своё.</summary>
    public abstract int EnergyUsage { get; }

    /// <summary>Статический метод: вызывается через имя класса, без объекта.</summary>
    public static int GetIssuedCount() => _lastSerial;

    private static string NextSerial() => $"MOD-{++_lastSerial:D3}";

    /// <summary>Полная (глубокая) копия нужного типа через ссылку на базовый класс.</summary>
    public abstract BaseModule Clone();

    /// <summary>
    /// Поверхностная копия: MemberwiseClone копирует поля как есть,
    /// поэтому копия и оригинал делят один энергоконтур и один серийный номер.
    /// </summary>
    public BaseModule ShallowCopy() => (BaseModule)MemberwiseClone();

    public virtual string Describe()
    {
        string state = IsDestroyed ? "Разрушен" : "Работоспособен";
        return $"{Header()}, потребление {EnergyUsage} ед./сутки, {state}";
    }

    public void TakeDamage(int amount)
    {
        if (amount < 0)
        {
            Console.WriteLine("[BaseModule Error] Урон не может быть отрицательным!");
            return;
        }

        Durability = Math.Max(0, Durability - amount);
        Console.WriteLine($"[BaseModule] Отсек \"{Name}\" получил урон {amount}. Прочность: {Durability}%");
        if (IsDestroyed)
        {
            Console.WriteLine($"[BaseModule] Отсек \"{Name}\" переходит в состояние «Разрушен»");
        }
    }

    /// <summary>Ремонт. Правило: нельзя начать ремонт, если деталей меньше стоимости ремонта.</summary>
    /// <returns>Сколько деталей потрачено.</returns>
    public int Repair(int availableParts)
    {
        if (availableParts < RepairCost)
        {
            Console.WriteLine(
                $"[BaseModule Error] Ремонт \"{Name}\" невозможен: нужно {RepairCost} детали, на складе {availableParts}");
            return 0;
        }

        if (Durability == MaxDurability)
        {
            Console.WriteLine($"[BaseModule] Отсек \"{Name}\" цел, ремонт не нужен");
            return 0;
        }

        Durability = Math.Min(MaxDurability, Durability + RepairAmount);
        Console.WriteLine(
            $"[BaseModule] Отсек \"{Name}\" отремонтирован. Прочность: {Durability}%, потрачено деталей: {RepairCost}");
        return RepairCost;
    }

    public void RenameCircuit(string code) => Circuit.Rename(code);

    /// <summary>Отсек передаёт контуру сам себя.</summary>
    public void ReportToCircuit() => Circuit.ReportModule(this);

    /// <summary>Сравнение по содержимому: отсеки равны, если совпадают тип и серийный номер.</summary>
    public sealed override bool Equals(object? obj)
    {
        if (ReferenceEquals(this, obj))
        {
            return true;
        }

        return obj is BaseModule other && GetType() == other.GetType() && Serial == other.Serial;
    }

    /// <summary>Равные объекты обязаны иметь одинаковый хеш, поэтому хеш считается по тем же полям.</summary>
    public sealed override int GetHashCode() => HashCode.Combine(GetType(), Serial);

    public override string ToString() => Describe();

    /// <summary>Общая часть описания, из которой наследники собирают своё.</summary>
    protected string Header() => $"[{Serial}] {Name} (прочность {Durability}%, контур {Circuit.Code})";

    /// <summary>Проверка правила «разрушенный отсек не работает». Нужна наследникам перед выполнением своей функции.</summary>
    protected bool EnsureOperational(string action)
    {
        if (!IsDestroyed)
        {
            return true;
        }

        Console.WriteLine(
            $"[BaseModule Error] {action} невозможен(-на): отсек \"{Name}\" разрушен и не работает до ремонта!");
        return false;
    }
}
