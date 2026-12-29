namespace SpaceStationSurvival;

public enum Profession
{
    Engineer,
    Doctor,
    Pilot,
    Guard,
    Botanist,
}

public enum Status
{
    Healthy,
    Wounded,
    Dead,
}

/// <summary>Выживший. Здоровье и статус меняются только методами, которые соблюдают правила.</summary>
public class Survivor
{
    public const int DefaultMaxHealth = 100;

    public Survivor(string name, Profession profession, int maxHealth = DefaultMaxHealth)
        : this(name, profession, maxHealth, maxHealth, Status.Healthy)
    {
    }

    /// <summary>Восстановление из сохранения.</summary>
    public Survivor(string name, Profession profession, int maxHealth, int health, Status status)
    {
        if (maxHealth <= 0 || health < 0 || health > maxHealth || (health == 0) != (status == Status.Dead))
        {
            throw new ArgumentException($"Survivor: недопустимое состояние выжившего «{name}»");
        }

        Name = name;
        Profession = profession;
        MaxHealth = maxHealth;
        Health = health;
        Status = status;
    }

    public string Name { get; }

    public Profession Profession { get; }

    public int MaxHealth { get; }

    public int Health { get; private set; }

    public Status Status { get; private set; }

    /// <summary>Чем занят в эти сутки. У выжившего ровно одно задание, поэтому занятых не больше, чем живых.</summary>
    public Assignment Assignment { get; internal set; } = new Rest();

    public bool IsAlive => Status != Status.Dead;

    public bool IsHealthy => Status == Status.Healthy;

    /// <summary>Навык работает, только пока выживший здоров.</summary>
    public bool HasSkill(Profession profession) => IsHealthy && Profession == profession;

    public void LoseHealth(int amount)
    {
        if (amount < 0)
        {
            throw new ArgumentException("LoseHealth: урон не может быть отрицательным");
        }

        Health = Math.Max(0, Health - amount);
        if (Health == 0)
        {
            Status = Status.Dead;
            Assignment = new Rest();
        }
    }

    public void Wound(int damage)
    {
        LoseHealth(damage);
        if (IsAlive)
        {
            Status = Status.Wounded;
        }
    }

    /// <summary>Здоровье не превышает максимума; погибшего вылечить нельзя.</summary>
    public void Heal(int amount)
    {
        if (amount < 0)
        {
            throw new ArgumentException("Heal: лечение не может быть отрицательным");
        }

        if (IsAlive)
        {
            Health = Math.Min(MaxHealth, Health + amount);
        }
    }

    /// <summary>Полный курс в медотсеке: «Ранен» → «Здоров».</summary>
    public void Cure(int amount)
    {
        Heal(amount);
        if (IsAlive)
        {
            Status = Status.Healthy;
        }
    }
}
