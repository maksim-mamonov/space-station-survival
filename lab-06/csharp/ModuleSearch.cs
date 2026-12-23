namespace SpaceStationLab;

/// <summary>Перегрузка: одно действие «найти отсек» — две версии с разными параметрами.</summary>
public static class ModuleSearch
{
    /// <summary>По имени отсека.</summary>
    public static BaseModule? FindModule(IEnumerable<BaseModule> modules, string name) =>
        modules.FirstOrDefault(module => module.Name == name);

    /// <summary>По номеру из серийного номера MOD-NNN: 3 найдёт MOD-003.</summary>
    public static BaseModule? FindModule(IEnumerable<BaseModule> modules, int serialNumber) =>
        modules.FirstOrDefault(module => module.Serial == $"MOD-{serialNumber:D3}");
}
