namespace SpaceStationSurvival;

/// <summary>Собирает станцию для новой партии.</summary>
public static class StationFactory
{
    // Реактор первым: он даёт энергию, которую в те же сутки потребляют остальные
    private static readonly Func<string, BaseModule>[] ModuleMakers =
    {
        serial => new ReactorModule(serial),
        serial => new LifeSupportModule(serial),
        serial => new GreenhouseModule(serial),
        serial => new MedicalModule(serial),
        serial => new DefenseModule(serial),
        serial => new StorageModule(serial),
    };

    public static SpaceStation Create(Difficulty difficulty)
    {
        var station = new SpaceStation("Рассвет", CreateModules(), CreateCrew(), difficulty.StartStock);

        // После аварии станция уже повреждена
        station.LifeSupport.TakeDamage(30);
        station.Defense.TakeDamage(45);
        station.Storage.TakeDamage(20);
        return station;
    }

    public static List<BaseModule> CreateModules() =>
        ModuleMakers.Select((make, index) => make($"MOD-{index + 1:D3}")).ToList();

    private static List<Survivor> CreateCrew() => new()
    {
        new("Орлова", Profession.Engineer),
        new("Белова", Profession.Doctor, maxHealth: 90),
        new("Ветров", Profession.Pilot),
        new("Громов", Profession.Guard, maxHealth: 120),
        new("Лунина", Profession.Botanist, maxHealth: 90),
    };
}
