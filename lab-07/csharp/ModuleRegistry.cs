namespace SpaceStationLab;

/// <summary>
/// Реестр отсеков станции. List хранит ссылки на объекты разных классов иерархии напрямую,
/// умные указатели не нужны.
/// </summary>
public class ModuleRegistry
{
    private readonly List<BaseModule> _modules = new();

    /// <summary>Ниже этой прочности отсек пора ремонтировать.</summary>
    public int RepairThreshold { get; set; } = 60;

    public IReadOnlyList<BaseModule> Modules => _modules;

    public void Add(BaseModule module) => _modules.Add(module);

    /// <summary>Порядок CompareTo из ЛР 5: прочность, затем серийный номер.</summary>
    public void SortByDurability() => _modules.Sort((left, right) => left.CompareTo(right));

    public void SortByName() =>
        _modules.Sort((left, right) => string.Compare(left.Name, right.Name, StringComparison.CurrentCulture));

    public BaseModule? FindByPrefix(string prefix) =>
        _modules.Find(module => module.Name.StartsWith(prefix, StringComparison.Ordinal));

    public BaseModule? MostDamaged() => _modules.MinBy(module => module.Durability);

    public BaseModule? MostDurable() => _modules.MaxBy(module => module.Durability);

    public bool HasDestroyed() => _modules.Any(module => module.IsDestroyed);

    /// <summary>Лямбда читает свойство объекта: this захватывается неявно.</summary>
    public int CountNeedingRepair() => _modules.Count(module => module.Durability < RepairThreshold);

    public List<BaseModule> SelectNeedingRepair() =>
        _modules.Where(module => module.Durability < RepairThreshold).ToList();

    public List<string> GetNames() => _modules.Select(module => module.Name).ToList();

    /// <summary>Списать разрушенные отсеки.</summary>
    /// <returns>Сколько отсеков списано.</returns>
    public int RemoveDestroyed() => _modules.RemoveAll(module => module.IsDestroyed);
}
