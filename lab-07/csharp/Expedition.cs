namespace SpaceStationLab;

/// <summary>Куда можно отправить экспедицию.</summary>
public enum Zone
{
    Wreckage,
    CargoContainer,
    Asteroid,
}

public static class Expedition
{
    // Массив: зон всегда три, номер зоны — индекс
    private static readonly Supplies[] Loot =
    {
        new(0, 2, 6),    // обломки: в основном детали
        new(5, 10, 1),   // грузовой контейнер: провизия
        new(0, 0, 3, 8), // астероид: руда и топливо
    };

    /// <summary>Окно только для чтения: снаружи таблицу добычи не изменить.</summary>
    public static ReadOnlySpan<Supplies> ZoneLoot => Loot;

    public static Supplies LootOf(Zone zone) => Loot[(int)zone];

    /// <summary>
    /// Одна функция для массива, списка и любой их части. LINQ со Span не работает,
    /// поэтому здесь обычный цикл.
    /// </summary>
    public static Supplies Total(ReadOnlySpan<Supplies> amounts)
    {
        var sum = new Supplies();
        foreach (Supplies amount in amounts)
        {
            sum += amount;
        }

        return sum;
    }
}

/// <summary>Журнал добычи: кто сколько принёс. SortedDictionary обходится по порядку ключей.</summary>
public class LootLog
{
    private readonly SortedDictionary<string, Supplies> _byName = new(StringComparer.CurrentCulture);

    public IReadOnlyDictionary<string, Supplies> Records => _byName;

    /// <summary>В отличие от std::map, чтение отсутствующего ключа бросает исключение, поэтому TryGetValue.</summary>
    public void Add(string name, Supplies loot)
    {
        _byName.TryGetValue(name, out Supplies current);
        _byName[name] = current + loot;
    }

    public bool Contains(string name) => _byName.ContainsKey(name);
}
