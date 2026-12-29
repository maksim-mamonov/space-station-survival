namespace SpaceStationLab;

/// <summary>
/// Суточный расход экипажа. Правило пайка — не объект поведения IRationPolicy (ЛР 5),
/// а делегат в свойстве: его можно заменить любой лямбдой.
/// </summary>
public class RationCalculator
{
    private Func<int, Supplies> _rule;

    public RationCalculator(Func<int, Supplies> rule) =>
        _rule = rule ?? throw new ArgumentNullException(nameof(rule));

    /// <summary>Принимает число живых, возвращает расход.</summary>
    public Func<int, Supplies> Rule
    {
        get => _rule;
        set => _rule = value ?? throw new ArgumentNullException(nameof(value));
    }

    public Supplies DailyUsage(int crew) => Rule(crew);
}
