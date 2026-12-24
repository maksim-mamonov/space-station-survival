namespace SpaceStationSurvival;

/// <summary>Объект поведения: правило суточного пайка (шаблон «Стратегия»).</summary>
public interface IRationPolicy
{
    string Name { get; }

    /// <summary>Расход на одного живого выжившего. Кислорода не меньше 1.</summary>
    Supplies PerPerson { get; }

    /// <summary>Сколько здоровья теряет каждый из-за скудного пайка.</summary>
    int HealthPenalty { get; }

    Supplies DailyUsage(int crew) => PerPerson * crew;
}

public sealed class NormalRation : IRationPolicy
{
    public string Name => "обычный паёк";

    public Supplies PerPerson => new(Oxygen: 2, Food: 2);

    public int HealthPenalty => 0;
}

public sealed class EmergencyRation : IRationPolicy
{
    public string Name => "режим экономии";

    public Supplies PerPerson => new(Oxygen: 1, Food: 1);

    public int HealthPenalty => 6;
}
