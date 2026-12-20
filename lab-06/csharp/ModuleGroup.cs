namespace SpaceStationLab;

/// <summary>
/// Группа включаемых систем под одним управлением. Ограничение where T : IActivatable:
/// внутри класса у элементов можно вызывать только члены IActivatable.
/// </summary>
public class ModuleGroup<T> where T : IActivatable
{
    private readonly List<T> _items = new();

    public ModuleGroup(string name) => Name = name;

    public string Name { get; }

    public int Count => _items.Count;

    /// <summary>Индексатор вместо operator[]: возвращает T, у элемента доступны все члены его класса.</summary>
    public T this[int index] => _items[index];

    public void Add(T item) => _items.Add(item);

    public int CountActive() => _items.Count(item => item.IsActive);

    /// <summary>Включить все системы, пока хватает энергии; нехватка и разрушение — пропуск системы.</summary>
    public int ActivateAll(ref int stationEnergy)
    {
        Console.WriteLine($"[ModuleGroup {Name}] Включение {_items.Count} систем, энергии {stationEnergy}");
        int activated = 0;
        foreach (T item in _items)
        {
            try
            {
                item.Activate(ref stationEnergy);
                activated++;
            }
            catch (StationException e)
            {
                Console.WriteLine($"  [пропущено] {item.SystemName}: {e.Message}");
            }
        }

        return activated;
    }

    public List<T> ReleaseAll()
    {
        var released = new List<T>(_items);
        _items.Clear();
        return released;
    }

    /// <summary>Обобщённый метод: свой параметр U, любой наследник T.</summary>
    public void TakeAll<U>(ModuleGroup<U> other) where U : T
    {
        foreach (U item in other.ReleaseAll())
        {
            _items.Add(item); // U приводится к T неявно: U — наследник T
        }
    }
}
