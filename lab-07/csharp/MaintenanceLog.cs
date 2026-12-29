namespace SpaceStationLab;

/// <summary>
/// Журнал обслуживания. Читает internal-свойство BaseModule.RepairsDone: оно открыто всем
/// классам этой сборки, но не коду снаружи — ближайший аналог friend из C++.
/// </summary>
internal static class MaintenanceLog
{
    public static void Print(IEnumerable<BaseModule> modules)
    {
        foreach (BaseModule module in modules)
        {
            Console.WriteLine($"  {module.Name}: ремонтов {module.RepairsDone}, прочность {module.Durability}%");
        }
    }
}
