namespace SpaceStationLab;

/// <summary>Объект поведения: правило суточного пайка экипажа.</summary>
public interface IRationPolicy
{
    string Name { get; }

    /// <summary>Процентов баллона в сутки.</summary>
    double OxygenPerDay(int crew);

    /// <summary>Единиц провизии в сутки.</summary>
    int FoodPerDay(int crew);
}

/// <summary>Обычный паёк: 2% кислорода и 2 единицы провизии на человека.</summary>
public class NormalRation : IRationPolicy
{
    private const double OxygenPerPerson = 2.0;
    private const int FoodPerPerson = 2;

    public string Name => "обычный паёк";

    public double OxygenPerDay(int crew) => crew * OxygenPerPerson;

    public int FoodPerDay(int crew) => crew * FoodPerPerson;
}

/// <summary>
/// Экономия: 1% кислорода и 1 единица провизии на человека.
/// Меньше нельзя: суточный расход кислорода не меньше числа живых выживших.
/// </summary>
public class EmergencyRation : IRationPolicy
{
    private const double OxygenPerPerson = 1.0;
    private const int FoodPerPerson = 1;

    public string Name => "режим экономии";

    public double OxygenPerDay(int crew) => crew * OxygenPerPerson;

    public int FoodPerDay(int crew) => crew * FoodPerPerson;
}
