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

        WriteLine("=== СТАРТ ДЕМОНСТРАЦИОННОЙ ПРОГРАММЫ КОСМИЧЕСКОЙ СТАНЦИИ (ЛР 5, C#) ===");

        var mainTank = new OxygenTank(200, 100);

        PrintSection("1–3. ИНТЕРФЕЙС IActivatable: ВКЛЮЧЕНИЕ СИСТЕМ БЕЗ ЗНАНИЯ ИХ КЛАССОВ");
        var habitat = new LifeSupportModule("Жилой отсек", new PowerCircuit("H-1", 20));
        habitat.ConnectOxygenTank(mainTank);
        var bowTurret = new DefenseModule("Носовая турель", new PowerCircuit("D-1", 30), 70);
        var sternTurret = new DefenseModule("Кормовая турель", new PowerCircuit("D-2", 30), 40);

        WriteLine();
        WriteLine("[Класс наследует BaseModule и реализует IActivatable]");
        BaseModule asModule = bowTurret;
        IActivatable asSystem = bowTurret;
        WriteLine($"Как BaseModule:   {asModule.Serial}, прочность {asModule.Durability}%");
        WriteLine($"Как IActivatable: {asSystem.SystemName}, включение стоит {asSystem.ActivationCost} ед.");

        WriteLine();
        WriteLine("[PowerUpSystems получает только IActivatable]");
        int energy = 10;
        PowerUpSystems([habitat, bowTurret, sternTurret], ref energy);

        PrintSection("4. РАННЕЕ И ПОЗДНЕЕ СВЯЗЫВАНИЕ: new ПРОТИВ override");
        BaseModule module = new DefenseModule("Турель-3", new PowerCircuit("D-3", 30), 50);
        WriteLine("Объект — DefenseModule, ссылка — BaseModule");
        WriteLine($"module.Kind()     (скрыт словом new, по типу ссылки): {module.Kind()}");
        WriteLine($"module.Describe() (override, по типу объекта):        {module.Describe()}");
        var defense = (DefenseModule)module;
        WriteLine($"Через ссылку DefenseModule Kind(): {defense.Kind()}");

        PrintSection("5. ПРОВЕРКА ТИПА: is И as");
        var greenhouse = new LifeSupportModule("Оранжерея", new PowerCircuit("H-2", 20));
        greenhouse.ConnectOxygenTank(mainTank);
        var modules = new ModuleList
        {
            greenhouse,
            new StorageModule("Склад деталей", new PowerCircuit("S-1", 10), 20, 4),
            new DefenseModule("Турель-4", new PowerCircuit("D-4", 30), 60),
        };

        energy = 20;
        WriteLine($"Энергии: {energy}");
        foreach (BaseModule item in modules)
        {
            // is с объявлением переменной: проверка и приведение сразу
            if (item is IActivatable system)
            {
                WriteLine($"{item.Name}: реализует IActivatable, включаем");
                system.Activate(ref energy);
            }
            else
            {
                WriteLine($"{item.Name}: пассивный отсек, включать нечего");
            }
        }
        WriteLine($"Энергии осталось: {energy}");

        // as: null, если объект не реализует интерфейс
        var maybe = modules[1] as IActivatable;
        WriteLine($"modules[1] as IActivatable: {(maybe is null ? "null — склад не включается" : maybe.SystemName)}");

        PrintSection("6. СТАНДАРТНЫЙ ИНТЕРФЕЙС IComparable: ОЧЕРЕДЬ РЕМОНТА");
        modules[0].TakeDamage(30);
        modules[1].TakeDamage(60);
        modules[2].TakeDamage(10);
        modules.Sort(); // List.Sort знает только о IComparable<BaseModule>
        WriteLine("После Sort() — сначала самые повреждённые:");
        foreach (BaseModule item in modules)
        {
            WriteLine($"  {item.Durability,3}%  {item.Name}");
        }

        PrintSection("7. КОНФИГУРИРОВАНИЕ: ПРАВИЛО ПАЙКА СТАНЦИИ (IRationPolicy)");
        WriteLine("[Статическое: правило задаётся при создании]");
        var station = new SpaceStation("Мир-3", "Центральный узел", 4, 30, new NormalRation());
        station.ConnectOxygenTank(mainTank);
        station.ActivateStation();
        station.RunDay();
        station.RunDay();

        WriteLine();
        WriteLine("[Динамическое: запасы тают — переход на режим экономии]");
        station.RationPolicy = new EmergencyRation();
        station.RunDay();
        WriteLine("Класс SpaceStation не менялся: расход изменился за счёт другого объекта поведения");

        PrintSection("8. ИСКЛЮЧЕНИЯ: ПРАВИЛА СТАНЦИИ");
        var storage = new StorageModule("Склад", new PowerCircuit("S-2", 10), 20, 4);
        var turret = new DefenseModule("Турель-5", new PowerCircuit("D-5", 30), 80);

        WriteLine();
        WriteLine("[Ремонт: на складе 4 детали, два повреждённых отсека]");
        turret.TakeDamage(40);
        storage.TakeDamage(20);
        foreach (BaseModule item in new BaseModule[] { turret, storage })
        {
            try
            {
                int spent = item.Repair(storage.Parts);
                storage.TakeParts(spent);
            }
            catch (NotEnoughResourceException e)
            {
                WriteLine($"Ремонт «{item.Name}» отложен до экспедиции: {e.Message}");
            }
        }
        WriteLine($"Деталей на складе: {storage.Parts}");

        WriteLine();
        WriteLine("[Сценарий «пираты»: энергии 0, защита не срабатывает; finally — запись в журнал]");
        energy = 0;
        int food = 20;
        RepelPirates(turret, ref energy, ref food);
        WriteLine($"Энергия не изменилась: {energy}, щит поднят: {turret.IsActive}");

        WriteLine();
        WriteLine("[Успех после пополнения энергии]");
        energy = 12;
        RepelPirates(turret, ref energy, ref food);

        WriteLine();
        WriteLine("[Разрушенный отсек не работает]");
        turret.TakeDamage(100);
        try
        {
            turret.Activate(ref energy);
        }
        catch (NotEnoughResourceException e) // от частного к общему
        {
            WriteLine($"Нехватка: {e.Message}");
        }
        catch (ModuleDestroyedException e)
        {
            WriteLine($"{e.Message} — отсек поставлен в очередь на ремонт");
        }
        catch (StationException e)
        {
            WriteLine($"Нарушение правил станции: {e.Message}");
        }

        WriteLine();
        WriteLine("[Модуль без баллона: общий тип StationException]");
        var empty = new LifeSupportModule("Аварийный отсек", new PowerCircuit("E-1", 20));
        try
        {
            empty.Activate(ref energy);
        }
        catch (NotEnoughResourceException e)
        {
            WriteLine($"Нехватка: {e.Message}");
        }
        catch (StationException e)
        {
            WriteLine($"Нарушение правил станции: {e.Message}. Энергия не списана: {energy}");
        }

        WriteLine();
        WriteLine("[Провизии не хватает: станция переходит на экономию и пробует снова]");
        var outpost = new SpaceStation("Форпост-1", "Узел Ф-1", 3, 4, new NormalRation());
        outpost.ConnectOxygenTank(new OxygenTank(100, 50));
        outpost.ActivateStation();
        try
        {
            outpost.RunDay();
        }
        catch (NotEnoughResourceException e)
        {
            WriteLine(e.Message);
            outpost.RationPolicy = new EmergencyRation();
            outpost.RunDay();
        }

        WriteLine();
        WriteLine("[Ошибка программиста: отрицательный урон — ArgumentException]");
        try
        {
            storage.TakeDamage(-5);
        }
        catch (StationException e)
        {
            WriteLine($"Нарушение правил станции: {e.Message}");
        }
        catch (ArgumentException e)
        {
            WriteLine($"Ошибка в программе: {e.Message}");
        }

        WriteLine();
        WriteLine("=== КОНЕЦ ПРОГРАММЫ ===");
    }

    /// <summary>
    /// Работает только через интерфейс: не знает ни про жизнеобеспечение, ни про щиты.
    /// Здесь понятно, что делать с нехваткой энергии или разрушенным отсеком: пропустить систему.
    /// </summary>
    private static void PowerUpSystems(IReadOnlyList<IActivatable> systems, ref int stationEnergy)
    {
        WriteLine($"Энергии на станции: {stationEnergy}");
        foreach (IActivatable system in systems)
        {
            WriteLine($"Включение: {system.SystemName} (нужно {system.ActivationCost} ед.)");
            try
            {
                system.Activate(ref stationEnergy);
            }
            catch (NotEnoughResourceException e)
            {
                WriteLine($"  [пропущено] {e.Message}");
            }
            catch (ModuleDestroyedException e)
            {
                WriteLine($"  [пропущено] {e.Message}");
            }
        }

        int active = systems.Count(system => system.IsActive);
        WriteLine($"Включено систем: {active} из {systems.Count}, энергии осталось: {stationEnergy}");
    }

    private static void RepelPirates(DefenseModule turret, ref int energy, ref int food)
    {
        try
        {
            turret.Activate(ref energy);
            WriteLine("Пираты отступили");
        }
        catch (NotEnoughResourceException e)
        {
            food /= 2;
            WriteLine($"{e.Message} — пираты забрали половину провизии, осталось {food}");
        }
        finally
        {
            // Выполняется при любом исходе: и после успеха, и после исключения
            WriteLine("[журнал] встреча с пиратами записана");
        }
    }

    private static void PrintSection(string title)
    {
        WriteLine();
        WriteLine($"--- {title} ---");
    }
}
