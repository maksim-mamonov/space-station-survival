using System.Text;
// using static: статические члены Console без имени класса — WriteLine(...) вместо Console.WriteLine(...)
using static System.Console;
// Псевдоним типа: короткое имя для списка отсеков станции
using ModuleList = System.Collections.Generic.List<SpaceStationLab.BaseModule>;

namespace SpaceStationLab;

public static class Program
{
    public static void Main()
    {
        OutputEncoding = Encoding.UTF8;

        WriteLine("=== СТАРТ ДЕМОНСТРАЦИОННОЙ ПРОГРАММЫ КОСМИЧЕСКОЙ СТАНЦИИ (ЛР 4, C#) ===");

        // var module = new BaseModule(...); — не скомпилируется: класс abstract

        PrintSection("1. ВЫЗОВ КОНСТРУКТОРА БАЗОВОГО КЛАССА: base(...) И this(...)");
        WriteLine("[с параметрами]");
        var lifeSupport = new LifeSupportModule("Отсек А-1", new PowerCircuit("A-1", 20));
        WriteLine("[по умолчанию: this(...) вызывает конструктор с параметрами]");
        var defaultModule = new LifeSupportModule();
        WriteLine("[защитный отсек]");
        var defense = new DefenseModule("Турель-1", new PowerCircuit("D-1", 30), 50);

        PrintSection("2. ПЕРЕОПРЕДЕЛЕНИЕ Describe(): С base.Describe() И БЕЗ");
        WriteLine($"LifeSupportModule (дополняет): {lifeSupport.Describe()}");
        WriteLine($"DefenseModule (заменяет):      {defense.Describe()}");
        WriteLine($"Безымянный модуль:             {defaultModule}");

        WriteLine();
        WriteLine("[Сценарий «пираты»: защита при нулевой энергии]");
        int stationEnergy = 0;
        defense.Activate(ref stationEnergy);
        stationEnergy = 12;
        WriteLine($"Энергия пополнена до {stationEnergy}");
        defense.Activate(ref stationEnergy);

        PrintSection("3. ПОВЕРХНОСТНАЯ КОПИЯ: MemberwiseClone()");
        BaseModule shallow = defense.ShallowCopy();
        WriteLine("Переименование контура КОПИИ в D-5:");
        shallow.RenameCircuit("D-5");
        WriteLine($"Оригинал: {defense.Describe()}");
        WriteLine($"Копия:    {shallow.Describe()}");
        WriteLine("Контур общий: изменение через копию затронуло оригинал");

        PrintSection("4. ГЛУБОКАЯ КОПИЯ: КОНСТРУКТОР КОПИРОВАНИЯ, Clone() И DeepCopy()");
        var tank = new OxygenTank(150, 100);
        lifeSupport.ConnectOxygenTank(tank);
        lifeSupport.StartModule();

        WriteLine("[конструктор копирования]");
        var copy = new LifeSupportModule(lifeSupport);
        copy.RenameCircuit("A-9");
        WriteLine("Расход 25% через КОПИЮ:");
        copy.ConsumeModuleOxygen(25);
        WriteLine($"Оригинал: {lifeSupport.Describe()}");
        WriteLine($"Копия:    {copy.Describe()}");
        WriteLine("Контур у копии свой (A-1 у оригинала не изменился), а баллон общий (агрегация)");

        WriteLine();
        WriteLine("[Clone() через ссылку на базовый класс]");
        BaseModule prototype = defense;
        BaseModule twin = prototype.Clone();
        twin.RenameCircuit("D-7");
        twin.TakeDamage(30);
        WriteLine($"Прототип: {prototype.Describe()}");
        WriteLine($"Клон:     {twin.Describe()}");

        WriteLine();
        WriteLine("[DeepCopy(): MemberwiseClone + замена контура]");
        DefenseModule deep = defense.DeepCopy();
        deep.RenameCircuit("D-8");
        WriteLine($"Оригинал: {defense.Describe()}");
        WriteLine($"Копия:    {deep.Describe()}");

        PrintSection("5. СРАВНЕНИЕ ПО СОДЕРЖИМОМУ: Equals И GetHashCode");
        WriteLine($"defense == shallow (ссылки):          {defense == shallow}");
        WriteLine($"defense.Equals(shallow) (тот же номер): {defense.Equals(shallow)}");
        WriteLine($"defense.Equals(twin) (новый номер):     {defense.Equals(twin)}");
        WriteLine($"Хеши defense и shallow совпадают:      {defense.GetHashCode() == shallow.GetHashCode()}");
        var registry = new HashSet<BaseModule> { defense, shallow, twin };
        WriteLine($"В HashSet добавлено 3 ссылки, хранится {registry.Count} отсека: shallow — тот же блок, что defense");

        PrintSection("6. this: ПЕРЕДАЧА ТЕКУЩЕГО ОБЪЕКТА ДРУГОМУ ОБЪЕКТУ");
        lifeSupport.ReportToCircuit();

        PrintSection("7. СТАТИЧЕСКИЕ ЧЛЕНЫ");
        WriteLine($"BaseModule.GetIssuedCount() = {BaseModule.GetIssuedCount()} (серийных номеров выдано за всё время)");

        PrintSection("8. СПИСОК ОТСЕКОВ (ModuleList — псевдоним List<BaseModule>): СУТКИ НА СТАНЦИИ");
        var modules = new ModuleList
        {
            lifeSupport,
            new DefenseModule("Носовая турель", new PowerCircuit("D-9", 30), 70),
            new LifeSupportModule("Оранжерея", new PowerCircuit("H-2", 20)),
        };

        int totalEnergy = 0;
        foreach (BaseModule module in modules)
        {
            WriteLine($"  {module.Describe()}");
            totalEnergy += module.EnergyUsage;
        }
        WriteLine($"Суммарное потребление энергии за сутки: {totalEnergy} ед.");

        WriteLine();
        WriteLine("[Событие: метеоритный дождь]");
        modules[0].TakeDamage(30);
        modules[1].TakeDamage(100);
        modules[2].TakeDamage(10);

        WriteLine();
        WriteLine("[Ремонт: на складе 4 детали]");
        int parts = 4;
        foreach (BaseModule module in modules)
        {
            parts -= module.Repair(parts);
        }
        WriteLine($"Деталей осталось: {parts}");

        WriteLine();
        WriteLine("[Станция: композиция с модулем-наследником]");
        var station = new SpaceStation("Мир-3", "Центральный узел");
        station.ConnectOxygenTank(tank);
        station.ActivateStation();
        station.PerformLifeSupportCheck(10);
        WriteLine(station);

        WriteLine();
        WriteLine("=== КОНЕЦ ПРОГРАММЫ ===");
    }

    private static void PrintSection(string title)
    {
        WriteLine();
        WriteLine($"--- {title} ---");
    }
}
