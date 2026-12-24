namespace SpaceStationSurvival;

/// <summary>
/// Отсек станции. Общее для всех: номер, имя, прочность, ремонт и правило «разрушенный не работает».
/// Чем отсек полезен, определяет наследник.
/// </summary>
public abstract class BaseModule : IComparable<BaseModule>
{
    public const int MaxDurability = 100;
    public const int RepairCost = 3;
    public const int RepairAmount = 25;
    public const int EngineerRepairBonus = 15;

    protected BaseModule(string serial, string name)
    {
        Serial = serial;
        Name = name;
    }

    public string Serial { get; }

    public string Name { get; }

    public int Durability { get; private set; } = MaxDurability;

    /// <summary>Становится true при нулевой прочности и снимается только при полном восстановлении.</summary>
    public bool IsDestroyed { get; private set; }

    /// <summary>Энергии в сутки, пока отсек работает.</summary>
    public abstract int EnergyUsage { get; }

    /// <summary>Коротко: что отсек даёт станции.</summary>
    public abstract string Purpose { get; }

    /// <summary>Есть ли смысл назначать сюда людей.</summary>
    public virtual bool AcceptsWorkers => false;

    /// <summary>Потребляет ли отсек энергию и производит ли что-нибудь в эти сутки.</summary>
    public virtual bool IsRunning => !IsDestroyed;

    /// <summary>Сколько отсек даст за сутки с такими работниками. Разрушенный или выключенный — ничего.</summary>
    public Supplies DailyOutput(IReadOnlyCollection<Survivor> workers) => IsRunning ? Produce(workers) : default;

    public void TakeDamage(int amount)
    {
        if (amount < 0)
        {
            throw new ArgumentException("TakeDamage: урон не может быть отрицательным");
        }

        Durability = Math.Max(0, Durability - amount);
        if (Durability == 0)
        {
            IsDestroyed = true;
        }
    }

    /// <summary>Ремонт за <see cref="RepairCost"/> деталей. Инженер восстанавливает больше.</summary>
    public void Repair(Survivor worker)
    {
        int amount = RepairAmount + (worker.HasSkill(Profession.Engineer) ? EngineerRepairBonus : 0);
        Durability = Math.Min(MaxDurability, Durability + amount);
        if (Durability == MaxDurability)
        {
            IsDestroyed = false;
        }
    }

    /// <summary>Очередь ремонта: сначала самые повреждённые, затем по номеру.</summary>
    public int CompareTo(BaseModule? other)
    {
        if (other is null)
        {
            return 1;
        }

        int byDurability = Durability.CompareTo(other.Durability);
        return byDurability != 0 ? byDurability : string.CompareOrdinal(Serial, other.Serial);
    }

    public override string ToString() => $"[{Serial}] {Name}, прочность {Durability}%";

    internal virtual void RestoreState(int durability, bool isDestroyed, bool isActive)
    {
        if (durability is < 0 or > MaxDurability || (durability == 0 && !isDestroyed)
            || (durability == MaxDurability && isDestroyed))
        {
            throw new ArgumentException($"BaseModule: недопустимое состояние отсека «{Name}»");
        }

        Durability = durability;
        IsDestroyed = isDestroyed;
    }

    protected virtual Supplies Produce(IReadOnlyCollection<Survivor> workers) => default;

    protected void EnsureOperational()
    {
        if (IsDestroyed)
        {
            throw new ModuleDestroyedException(Name);
        }
    }
}
