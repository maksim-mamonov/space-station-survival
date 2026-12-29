using System.Text;
// using static: статические члены без имени класса — WriteLine(...), FindModule(...), DaysLeft(...)
using static System.Console;
using static SpaceStationLab.ModuleSearch;
using static SpaceStationLab.Reserve;
// Псевдоним типа: короткое имя для списка отсеков станции
using ModuleList = System.Collections.Generic.List<SpaceStationLab.BaseModule>;

namespace SpaceStationLab;

public static class Program
{
    public static void Main()
    {
        OutputEncoding = Encoding.UTF8;

        WriteLine("=== СТАРТ ДЕМОНСТРАЦИОННОЙ ПРОГРАММЫ КОСМИЧЕСКОЙ СТАНЦИИ (ЛР 6, C#) ===");

        var mainTank = new OxygenTank(200, 100);

        WriteLine();
        WriteLine("[Отсеки станции]");
        var habitat = new LifeSupportModule("Жилой отсек", new PowerCircuit("H-1", 20));
        habitat.ConnectOxygenTank(mainTank);
        var bowTurret = new DefenseModule("Носовая турель", new PowerCircuit("D-1", 30), 70);
        var storage = new StorageModule("Склад", new PowerCircuit("S-1", 10), 20, 6);
        var sternTurret = new DefenseModule("Кормовая турель", new PowerCircuit("D-2", 30), 40);
        var modules = new ModuleList { habitat, bowTurret, storage, sternTurret };

        PrintSection("1. ПЕРЕГРУЗКА: FindModule ПО ИМЕНИ И ПО НОМЕРУ");
        PrintFound("FindModule(modules, \"Склад\")", FindModule(modules, "Склад")); // версия со string
        PrintFound("FindModule(modules, 2)", FindModule(modules, 2));               // версия с int
        PrintFound("FindModule(modules, \"Оранжерея\")", FindModule(modules, "Оранжерея"));

        PrintSection("2. ОПЕРАТОРЫ Supplies: +, -, * (СОСТАВНЫЕ +=, -=, *= — АВТОМАТИЧЕСКИ)");
        const int crew = 4;
        var perPerson = new Supplies(2, 2);
        var stock = new Supplies(60, 30, 6, 12);
        WriteLine($"Запас станции:          {stock}");

        Supplies daily = perPerson * crew;
        WriteLine($"Суточный расход на {crew}:   {daily}");
        WriteLine($"То же через 4 * паёк:   {crew * perPerson}");

        Supplies week = daily;
        week *= 7; // в C# составной оператор выводится из *
        WriteLine($"На неделю (*= 7):       {week}");
        WriteLine($"Хватит на неделю: {stock.Covers(week)}");

        stock -= daily;
        WriteLine($"После суток (-=):       {stock}");
        stock += new Supplies(0, 5, 3); // добыча экспедиции
        WriteLine($"Добыча экспедиции (+=): {stock}");

        Supplies trade = stock - new Supplies(0, 0, 3) + new Supplies(0, 0, 0, 10);
        WriteLine($"После обмена (-, +):    {trade}");
        WriteLine($"trade == stock: {trade == stock}, trade != stock: {trade != stock}");
        WriteLine($"daily == perPerson * 4: {daily == perPerson * 4} (record struct сравнивает поля)");

        PrintSection("2. ОПЕРАТОРЫ BaseModule: == И != ПОВЕРХ Equals ИЗ ЛР 4");
        BaseModule shallow = bowTurret.ShallowCopy(); // другой объект, тот же серийный номер
        BaseModule clone = bowTurret.Clone();         // другой объект, новый серийный номер
        WriteLine($"bowTurret == shallow: {bowTurret == shallow} (тот же блок: {bowTurret.Serial} и {shallow.Serial})");
        WriteLine($"ReferenceEquals(bowTurret, shallow): {ReferenceEquals(bowTurret, shallow)} (объекты разные)");
        WriteLine($"bowTurret != clone:   {bowTurret != clone} ({bowTurret.Serial} и {clone.Serial})");

        WriteLine();
        WriteLine("[Сравнение для сортировки — CompareTo из ЛР 5, вывод — ToString из ЛР 3]");
        habitat.TakeDamage(30);
        bowTurret.TakeDamage(60);
        sternTurret.TakeDamage(30);
        modules.Sort();
        foreach (BaseModule module in modules)
        {
            WriteLine($"  {module}");
        }

        PrintSection("3. ВМЕСТО friend: ДОСТУП internal В ПРЕДЕЛАХ СБОРКИ");
        storage.TakeParts(bowTurret.Repair(storage.Parts));
        storage.TakeParts(sternTurret.Repair(storage.Parts));
        WriteLine("MaintenanceLog читает internal-свойство RepairsDone:");
        MaintenanceLog.Print(modules);

        PrintSection("4. ОБОБЩЁННЫЙ МЕТОД DaysLeft<T> where T : INumber<T>");
        var ration = new NormalRation();
        const int food = 30;
        WriteLine($"Провизии {food} ед., расход {ration.FoodPerDay(crew)} в сутки: хватит на " +
            $"{DaysLeft(food, ration.FoodPerDay(crew))} сут. (T = int)");
        WriteLine($"Кислорода {mainTank.OxygenLevel}%, расход {ration.OxygenPerDay(crew)}% в сутки: хватит на " +
            $"{DaysLeft(mainTank.OxygenLevel, ration.OxygenPerDay(crew))} сут. (T = double)");
        WriteLine($"DaysLeft<double>(7, 2.5) = {DaysLeft<double>(7, 2.5)}");
        // DaysLeft(new Supplies(10), new Supplies(2)); // не скомпилируется: Supplies не реализует INumber<Supplies>

        PrintSection("5. ОБОБЩЁННЫЙ КЛАСС ModuleGroup<T> where T : IActivatable");
        var shields = new ModuleGroup<DefenseModule>("Щиты");
        shields.Add(new DefenseModule("Турель Щ-1", new PowerCircuit("D-5", 30), 50));
        shields.Add(new DefenseModule("Турель Щ-2", new PowerCircuit("D-6", 30), 90));

        var lifeSupport = new ModuleGroup<LifeSupportModule>("Жизнеобеспечение");
        var greenhouse = new LifeSupportModule("Оранжерея", new PowerCircuit("H-2", 20));
        greenhouse.ConnectOxygenTank(mainTank);
        lifeSupport.Add(greenhouse);

        // var storages = new ModuleGroup<StorageModule>("Склады"); // не скомпилируется: склад не IActivatable

        WriteLine();
        WriteLine("[Индексатор возвращает DefenseModule: свойства щита без приведения]");
        WriteLine($"shields[1].ShieldStrength = {shields[1].ShieldStrength}");

        WriteLine();
        WriteLine("[ActivateAll, CountActive]");
        int energy = 8;
        lifeSupport.ActivateAll(ref energy);
        shields.ActivateAll(ref energy);
        WriteLine($"Щиты: включено {shields.CountActive()} из {shields.Count}, энергии осталось {energy}");

        WriteLine();
        WriteLine("[Обобщённый метод TakeAll<U>: общая группа ModuleGroup<IActivatable>]");
        var allSystems = new ModuleGroup<IActivatable>("Все системы");
        allSystems.TakeAll(shields);     // U = DefenseModule
        allSystems.TakeAll(lifeSupport); // U = LifeSupportModule
        // shields.TakeAll(allSystems);  // не скомпилируется: IActivatable не наследник DefenseModule
        WriteLine($"В общей группе: {allSystems.Count}, в группе щитов: {shields.Count}, " +
            $"в группе жизнеобеспечения: {lifeSupport.Count}");
        WriteLine($"allSystems[2] — IActivatable: {allSystems[2].SystemName}, включена: {allSystems[2].IsActive}");

        WriteLine();
        WriteLine("=== КОНЕЦ ПРОГРАММЫ ===");
    }

    private static void PrintFound(string query, BaseModule? module) =>
        WriteLine($"  {query} -> {module?.Describe() ?? "не найден"}");

    private static void PrintSection(string title)
    {
        WriteLine();
        WriteLine($"--- {title} ---");
    }
}
