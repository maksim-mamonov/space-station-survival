namespace SpaceStationSurvival;

/// <summary>Уровень сложности — набор чисел, код правил от него не зависит.</summary>
public sealed record Difficulty(
    string Name,
    Supplies StartStock,
    int BadEventChance,
    int GoodEventChance,
    int PirateStrength,
    int RescueDay,
    int RescueEnergy)
{
    public static IReadOnlyList<Difficulty> All { get; } = new Difficulty[]
    {
        new("лёгкая", new(36, 32, 12, 18, 3), 50, 25, 28, 10, 36),
        new("обычная", new(28, 24, 9, 12, 2), 62, 18, 36, 12, 44),
        new("тяжёлая", new(22, 18, 7, 8, 2), 66, 14, 40, 14, 48),
    };
}
