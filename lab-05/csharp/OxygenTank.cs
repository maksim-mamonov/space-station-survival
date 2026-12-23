namespace SpaceStationLab;

/// <summary>
/// Кислородный баллон: хранит текущий запас кислорода и управляет его расходом и пополнением.
/// </summary>
public class OxygenTank
{
    private const double MaxLevel = 100.0;

    public OxygenTank(int capacity, double initialLevel)
    {
        Capacity = capacity;
        OxygenLevel = initialLevel;
        Console.WriteLine($"[OxygenTank] Создан баллон емкостью {Capacity} с уровнем кислорода {OxygenLevel}%");
    }

    /// <summary>Максимальная емкость баллона. Задается при создании и не меняется.</summary>
    public int Capacity { get; }

    /// <summary>Текущий уровень кислорода в процентах. Изменить его может только сам баллон.</summary>
    public double OxygenLevel { get; private set; }

    /// <summary>
    /// Расходует кислород. Правило: нельзя израсходовать больше, чем осталось в баллоне,
    /// иначе <see cref="NotEnoughResourceException"/>.
    /// </summary>
    public void ConsumeOxygen(double amount)
    {
        if (amount < 0)
        {
            throw new ArgumentException("ConsumeOxygen: расход не может быть отрицательным");
        }

        // Проверка — до изменения уровня: при исключении баллон остаётся как был
        if (OxygenLevel - amount < 0)
        {
            throw new NotEnoughResourceException("кислород (%)", amount, OxygenLevel);
        }

        OxygenLevel -= amount;
        Console.WriteLine($"[OxygenTank] Израсходовано {amount}%. Остаток: {OxygenLevel}%");
    }

    public void Refill()
    {
        OxygenLevel = MaxLevel;
        Console.WriteLine($"[OxygenTank] Баллон полностью заправлен. Уровень: {OxygenLevel}%");
    }

    public override string ToString() => $"Баллон (емкость {Capacity}, уровень {OxygenLevel}%)";
}
