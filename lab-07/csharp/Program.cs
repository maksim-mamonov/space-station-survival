using System.Runtime.InteropServices;
using System.Text;
using static System.Console;

namespace SpaceStationLab;

public static class Program
{
    public static void Main()
    {
        OutputEncoding = Encoding.UTF8;

        WriteLine("=== СТАРТ ДЕМОНСТРАЦИОННОЙ ПРОГРАММЫ КОСМИЧЕСКОЙ СТАНЦИИ (ЛР 7, C#) ===");

        ShowContainers();
        ShowRegistry();
        ShowCrewQueries();
        ShowVisits();
        ShowCapture();
        ShowFunctionProperty();

        WriteLine();
        WriteLine("=== КОНЕЦ ПРОГРАММЫ ===");
    }

    private static void ShowContainers()
    {
        PrintSection("1. КОНТЕЙНЕРЫ: массив, LinkedList, SortedDictionary, Span");

        PrintAll("Supplies[] — добыча по зонам", Expedition.ZoneLoot.ToArray());
        WriteLine($"LootOf(Zone.Asteroid): {Expedition.LootOf(Zone.Asteroid)}");

        var docking = new LinkedList<ShipSignal>(new[]
        {
            ShipSignal.Parse("TRADER|Меркурий|детали"),
            ShipSignal.Parse("PIRATE|Чёрная комета|провизия"),
            ShipSignal.Parse("RESCUE|Надежда|энергия"),
        });
        PrintAll("LinkedList — очередь кораблей к шлюзу", docking);

        // Find возвращает узел списка — аналог итератора; удаление узла не сдвигает остальные
        LinkedListNode<ShipSignal>? pirate = docking.Find(ShipSignal.Parse("PIRATE|Чёрная комета|провизия"));
        if (pirate is not null)
        {
            WriteLine($"Find нашёл: {pirate.Value} — отогнан, удаляем из середины");
            docking.Remove(pirate);
        }

        PrintAll("Очередь после Remove", docking);

        var log = new LootLog();
        log.Add("Орлова", Expedition.LootOf(Zone.Wreckage));
        log.Add("Ветров", Expedition.LootOf(Zone.CargoContainer));
        log.Add("Орлова", Expedition.LootOf(Zone.Asteroid)); // вторая вылазка прибавляется к первой
        PrintAll("SortedDictionary — добыча по выжившим (обход по алфавиту)",
            log.Records.Select(record => $"{record.Key}: {record.Value}"));
        WriteLine($"Есть ли в журнале Громов: {log.Contains("Громов")}");

        var usage = new List<Supplies> { new(8, 8), new(8, 6), new(6, 4), new(6, 3) };
        ReadOnlySpan<Supplies> window = CollectionsMarshal.AsSpan(usage);
        WriteLine("ReadOnlySpan — Total для разных источников:");
        WriteLine($"  весь список расхода: {Expedition.Total(window)}");
        WriteLine($"  первые двое суток:   {Expedition.Total(window[..2])}");
        WriteLine($"  массив зон:          {Expedition.Total(Expedition.ZoneLoot)}");
    }

    private static ModuleRegistry CreateModules()
    {
        var registry = new ModuleRegistry();

        var habitat = new LifeSupportModule("Жилой отсек", new PowerCircuit("H-1", 20));
        habitat.ConnectOxygenTank(new OxygenTank(200, 100));
        habitat.TakeDamage(45);
        registry.Add(habitat);

        var bowTurret = new DefenseModule("Турель носовая", new PowerCircuit("D-1", 30), 70);
        bowTurret.TakeDamage(80);
        registry.Add(bowTurret);

        registry.Add(new StorageModule("Склад", new PowerCircuit("S-1", 10), 20, 6));

        var sternTurret = new DefenseModule("Турель кормовая", new PowerCircuit("D-2", 30), 40);
        sternTurret.TakeDamage(100);
        registry.Add(sternTurret);

        return registry;
    }

    private static void ShowRegistry()
    {
        PrintSection("1–2. List<BaseModule>: СОРТИРОВКА, ПОИСК, УДАЛЕНИЕ");

        ModuleRegistry registry = CreateModules();
        WriteLine();
        PrintAll("Отсеки в порядке добавления", registry.Modules);

        registry.SortByDurability();
        PrintAll("Sort по прочности", registry.GetNames());
        registry.SortByName();
        PrintAll("Sort по названию", registry.GetNames());

        WriteLine($"Find, название начинается с «Турель»: {registry.FindByPrefix("Турель")?.Name}");
        WriteLine($"FindByPrefix(\"Оранжерея\") вернул null: {registry.FindByPrefix("Оранжерея") is null}");
        WriteLine($"MinBy, самый повреждённый: {registry.MostDamaged()?.Name}, {registry.MostDamaged()?.Durability}%");
        WriteLine($"MaxBy, самый прочный: {registry.MostDurable()?.Name}, {registry.MostDurable()?.Durability}%");

        WriteLine($"Any, есть разрушенные: {registry.HasDestroyed()}");
        int removed = registry.RemoveDestroyed();
        WriteLine($"RemoveAll: списано отсеков {removed}, осталось {registry.Modules.Count}, " +
            $"есть разрушенные: {registry.HasDestroyed()}");

        WriteLine();
        WriteLine("[Захват this: лямбда в методе читает свойство RepairThreshold]");
        WriteLine($"Порог 60%: требуют ремонта {registry.CountNeedingRepair()}");
        registry.RepairThreshold = 30;
        WriteLine($"Порог 30%: требуют ремонта {registry.CountNeedingRepair()}");
        registry.RepairThreshold = 60;
        PrintAll("Where + ToList, подборка на ремонт", registry.SelectNeedingRepair());
    }

    private static List<Survivor> CreateCrew() => new()
    {
        new("Орлова", "инженер", 90, Status.Healthy),
        new("Ветров", "пилот", 35, Status.Wounded),
        new("Громов", "охранник", 0, Status.Dead),
        new("Белова", "врач", 60, Status.Healthy),
        new("Котов", "техник", 20, Status.Wounded),
    };

    private static void ShowCrewQueries()
    {
        PrintSection("2. ЗАПРОСЫ К ЭКИПАЖУ: ToList, Where, Remove, RemoveAll, Select");

        List<Survivor> crew = CreateCrew();
        PrintAll("Экипаж", crew);

        List<Survivor> snapshot = crew.ToList(); // состояние на начало суток
        crew.RemoveAll(survivor => survivor.Status == Status.Dead); // погибшие выбывают
        WriteLine($"RemoveAll: живых {crew.Count}, в копии на начало суток {snapshot.Count}");

        // Правило: в экспедицию идут только здоровые
        List<Survivor> ready = crew.Where(survivor => survivor.Status == Status.Healthy).ToList();
        PrintAll("Where + ToList, готовы к экспедиции", ready);

        // Remove убирает только первое совпадение, поэтому для всех вахт — RemoveAll
        var watch = new List<string> { "Орлова", "Котов", "Белова", "Котов" };
        watch.Remove("Котов");
        PrintAll("Remove, снята первая вахта Котова", watch);
        watch.RemoveAll(name => name == "Котов");
        PrintAll("RemoveAll, вахты без Котова", watch);

        PrintAll("Select, сколько здоровья восстановить",
            crew.Select(survivor => Survivor.MaxHealth - survivor.Health));

        // Where и Select ленивые, как std::views: запрос выполняется при обходе
        IEnumerable<string> wounded = crew
            .Where(survivor => survivor.Status == Status.Wounded)
            .Select(survivor => survivor.Name);
        crew.Add(new Survivor("Лунин", "геолог", 40, Status.Wounded)); // добавлен после создания запроса
        PrintAll("Where | Select, в медотсек (запрос видит и Лунина)", wounded);
    }

    private static void ShowVisits()
    {
        PrintSection("3. ВМЕСТО std::variant: abstract record И switch");

        var visits = new List<ShipVisit>
        {
            new PirateRaid(40, new Supplies(0, 6)),
            new TradeOffer(new Supplies(0, 0, 4), new Supplies(0, 0, 0, 10)),
            new TradeOffer(new Supplies(0, 0, 9), new Supplies(20)),
            new RescueOffer(15),
        };

        var stock = new Supplies(60, 20, 7, 8);
        WriteLine($"Запас: {stock}");
        foreach (ShipVisit visit in visits)
        {
            WriteLine($"  {VisitResolver.Resolve(visit, ref stock)}");
        }

        WriteLine($"Запас: {stock}");
        WriteLine($"Суммарный урон за все визиты: {visits.OfType<PirateRaid>().Sum(raid => raid.Damage)}");
        WriteLine($"Первый визит — пираты: {visits[0] is PirateRaid}");
    }

    private static void ShowCapture()
    {
        PrintSection("5. ЗАХВАТ: ЛЯМБДА ВИДИТ САМУ ПЕРЕМЕННУЮ");

        List<Survivor> crew = CreateCrew();
        int minHealth = 50;
        Func<Survivor, bool> isFit = survivor => survivor.Health >= minHealth;

        int copy = minHealth; // захват «по значению» — отдельная переменная, которую больше не меняют
        Func<Survivor, bool> isFitByCopy = survivor => survivor.Health >= copy;

        WriteLine($"minHealth = 50: сама переменная {crew.Count(isFit)}, копия {crew.Count(isFitByCopy)}");
        minHealth = 80; // лямбды уже созданы
        WriteLine($"minHealth = 80: сама переменная {crew.Count(isFit)} (видит 80), " +
            $"копия {crew.Count(isFitByCopy)} (всё ещё 50)");
    }

    private static void ShowFunctionProperty()
    {
        PrintSection("6. Func<int, Supplies> В СВОЙСТВЕ: ПРАВИЛО ПАЙКА");

        const int crew = 4;
        var calculator = new RationCalculator(people => new Supplies(2, 2) * people);
        WriteLine($"Обычный паёк:     {calculator.DailyUsage(crew)}");

        calculator.Rule = people => new Supplies(1, 1) * people;
        WriteLine($"Режим экономии:   {calculator.DailyUsage(crew)}");

        int foodLimit = 3; // провизии осталось мало
        calculator.Rule = people => new Supplies(people, Math.Min(people, foodLimit));
        WriteLine($"Последние запасы: {calculator.DailyUsage(crew)}");

        // Объект поведения из ЛР 5 тоже подключается через лямбду
        IRationPolicy policy = new NormalRation();
        calculator.Rule = people => new Supplies((int)policy.OxygenPerDay(people), policy.FoodPerDay(people));
        WriteLine($"NormalRation через лямбду: {calculator.DailyUsage(crew)}");
    }

    /// <summary>Вместо обобщённой лямбды C++ — обобщённый метод: тип T выводится из аргумента.</summary>
    private static void PrintAll<T>(string title, IEnumerable<T> items)
    {
        WriteLine($"{title}:");
        foreach (T item in items)
        {
            WriteLine($"  {item}");
        }
    }

    private static void PrintSection(string title)
    {
        WriteLine();
        WriteLine($"--- {title} ---");
    }
}
