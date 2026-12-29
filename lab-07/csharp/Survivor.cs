namespace SpaceStationLab;

public enum Status
{
    Healthy,
    Wounded,
    Dead,
}

/// <summary>Выживший: неизменяемые данные, правила к ним применяют запросы LINQ.</summary>
public record Survivor(string Name, string Profession, int Health, Status Status)
{
    public const int MaxHealth = 100;

    private string StatusName => Status switch
    {
        Status.Healthy => "здоров",
        Status.Wounded => "ранен",
        Status.Dead => "погиб",
        _ => "неизвестно",
    };

    public override string ToString() => $"{Name} ({Profession}, здоровье {Health}, {StatusName})";
}
