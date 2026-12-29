namespace SpaceStationLab;

/// <summary>
/// Отсек станции — абстрактный базовый класс. Общее для всех отсеков: серийный номер,
/// имя, прочность и энергоконтур. Энергопотребление у каждого вида отсека своё.
/// Реализует стандартный интерфейс IComparable: отсеки упорядочиваются для очереди ремонта.
/// </summary>
public abstract class BaseModule : IComparable<BaseModule>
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

    /// <summary>
    /// Сколько раз отсек ремонтировали. internal: видно всем классам этой сборки
    /// (журналу обслуживания), но не коду из других сборок.
    /// </summary>
    internal int RepairsDone { get; private set; }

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

    /// <summary>
    /// Невиртуальный метод: выбирается при компиляции по типу ссылки (раннее связывание).
    /// Наследник может только скрыть его словом new.
    /// </summary>
    public string Kind() => "отсек станции";

    /// <summary>
    /// Очередь ремонта: сначала самые повреждённые; при равной прочности — по серийному номеру,
    /// поэтому 0 получается только для того же отсека, что согласуется с Equals.
    /// </summary>
    public int CompareTo(BaseModule? other)
    {
        if (other is null)
        {
            return 1;
        }

        int byDurability = Durability.CompareTo(other.Durability);
        return byDurability != 0 ? byDurability : string.CompareOrdinal(Serial, other.Serial);
    }

    public void TakeDamage(int amount)
    {
        // Отрицательный урон — ошибка в программе, а не ситуация в игре
        if (amount < 0)
        {
            throw new ArgumentException("TakeDamage: урон не может быть отрицательным");
        }

        Durability = Math.Max(0, Durability - amount);
        Console.WriteLine($"[BaseModule] Отсек \"{Name}\" получил урон {amount}. Прочность: {Durability}%");
        if (IsDestroyed)
        {
            Console.WriteLine($"[BaseModule] Отсек \"{Name}\" переходит в состояние «Разрушен»");
        }
    }

    /// <summary>
    /// Ремонт. Правило: нельзя начать ремонт, если деталей меньше стоимости ремонта —
    /// тогда <see cref="NotEnoughResourceException"/>.
    /// </summary>
    /// <returns>Сколько деталей потрачено.</returns>
    public int Repair(int availableParts)
    {
        if (availableParts < RepairCost)
        {
            throw new NotEnoughResourceException("детали", RepairCost, availableParts);
        }

        if (Durability == MaxDurability)
        {
            Console.WriteLine($"[BaseModule] Отсек \"{Name}\" цел, ремонт не нужен");
            return 0;
        }

        Durability = Math.Min(MaxDurability, Durability + RepairAmount);
        RepairsDone++;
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

    /// <summary>
    /// == и != перегружаются парой и опираются на Equals из ЛР 4: отсеки равны,
    /// если совпадают тип и серийный номер. Без перегрузки == сравнивал бы ссылки.
    /// </summary>
    public static bool operator ==(BaseModule? left, BaseModule? right) =>
        left is null ? right is null : left.Equals(right);

    public static bool operator !=(BaseModule? left, BaseModule? right) => !(left == right);

    public override string ToString() => Describe();

    /// <summary>Общая часть описания, из которой наследники собирают своё.</summary>
    protected string Header() => $"[{Serial}] {Name} (прочность {Durability}%, контур {Circuit.Code})";

    /// <summary>
    /// Проверка правила «разрушенный отсек не работает». Нужна наследникам перед выполнением
    /// своей функции; бросает <see cref="ModuleDestroyedException"/>.
    /// </summary>
    protected void EnsureOperational(string action)
    {
        if (IsDestroyed)
        {
            throw new ModuleDestroyedException(Name, action);
        }
    }
}
