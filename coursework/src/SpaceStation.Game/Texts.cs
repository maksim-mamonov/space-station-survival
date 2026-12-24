namespace SpaceStationSurvival;

/// <summary>Русские названия для перечислений и заданий.</summary>
public static class Texts
{
    public static string Of(Profession profession) => profession switch
    {
        Profession.Engineer => "инженер",
        Profession.Doctor => "врач",
        Profession.Pilot => "пилот",
        Profession.Guard => "охранник",
        Profession.Botanist => "ботаник",
        _ => throw new ArgumentOutOfRangeException(nameof(profession)),
    };

    public static string Of(Status status) => status switch
    {
        Status.Healthy => "Здоров",
        Status.Wounded => "Ранен",
        Status.Dead => "Погиб",
        _ => throw new ArgumentOutOfRangeException(nameof(status)),
    };

    public static string Of(Assignment assignment) => assignment switch
    {
        Rest => "отдых",
        Treatment => "лечение в медотсеке",
        WorkIn work => $"работа: {work.Module.Name}",
        RepairOf repair => $"ремонт: {repair.Module.Name}",
        GoOutside expedition => $"экспедиция: {expedition.Zone.Name}",
        _ => throw new ArgumentOutOfRangeException(nameof(assignment)),
    };

    /// <summary>То же, но с подробностями для меню выбора.</summary>
    public static string Details(Assignment assignment) => assignment switch
    {
        Treatment => "Лечение в медотсеке (1 медикамент)",
        WorkIn work => $"Работа: {work.Module.Name} ({work.Module.Purpose})",
        RepairOf repair => $"Ремонт: {repair.Module.Name}, сейчас {repair.Module.Durability}% ({BaseModule.RepairCost} детали)",
        GoOutside { Zone: var zone } => $"Экспедиция: {zone.Name} ({zone.Description}; риск ранения {zone.Risk}%)",
        _ => "Отдых (восстановить немного здоровья)",
    };

    public static string Of(Outcome outcome) => outcome switch
    {
        Outcome.Evacuated => "эвакуация",
        Outcome.CrewDead => "экипаж погиб",
        Outcome.StationLost => "станция разрушена",
        _ => "не окончена",
    };

    public static ConsoleColor ColorOf(EntryKind kind) => kind switch
    {
        EntryKind.Good => ConsoleColor.Green,
        EntryKind.Warning => ConsoleColor.Yellow,
        EntryKind.Danger => ConsoleColor.Red,
        _ => ConsoleColor.Gray,
    };
}
