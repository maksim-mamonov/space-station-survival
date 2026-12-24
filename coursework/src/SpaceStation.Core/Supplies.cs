namespace SpaceStationSurvival;

/// <summary>
/// Припасы: кислород, провизия, детали, энергия и медикаменты — значимый тип.
/// Складываются (добыча), вычитаются (расход) и умножаются на число (паёк × экипаж).
/// </summary>
public readonly record struct Supplies(int Oxygen = 0, int Food = 0, int Parts = 0, int Energy = 0, int Medicine = 0)
{
    public bool IsEmpty => this == default;

    public static Supplies operator +(Supplies left, Supplies right) =>
        new(left.Oxygen + right.Oxygen, left.Food + right.Food, left.Parts + right.Parts,
            left.Energy + right.Energy, left.Medicine + right.Medicine);

    /// <summary>Отрицательных запасов не бывает: <see cref="NotEnoughResourceException"/>, если чего-то не хватает.</summary>
    public static Supplies operator -(Supplies left, Supplies right)
    {
        left.EnsureCovers(right);
        return new(left.Oxygen - right.Oxygen, left.Food - right.Food, left.Parts - right.Parts,
            left.Energy - right.Energy, left.Medicine - right.Medicine);
    }

    public static Supplies operator *(Supplies supplies, int count) =>
        new(supplies.Oxygen * count, supplies.Food * count, supplies.Parts * count,
            supplies.Energy * count, supplies.Medicine * count);

    /// <summary>Каждого ресурса не меньше, чем нужно.</summary>
    public bool Covers(Supplies need) =>
        Oxygen >= need.Oxygen && Food >= need.Food && Parts >= need.Parts && Energy >= need.Energy
        && Medicine >= need.Medicine;

    /// <summary>Не больше limit каждого ресурса: лишнее не помещается на склад.</summary>
    public Supplies LimitedTo(int limit) =>
        new(Math.Min(Oxygen, limit), Math.Min(Food, limit), Math.Min(Parts, limit),
            Math.Min(Energy, limit), Math.Min(Medicine, limit));

    /// <summary>Бросает исключение с названием первого недостающего ресурса.</summary>
    public void EnsureCovers(Supplies need)
    {
        foreach ((string name, int available, int required) in Compare(need))
        {
            if (available < required)
            {
                throw new NotEnoughResourceException(name, required, available);
            }
        }
    }

    public override string ToString()
    {
        var parts = Compare(default).Where(item => item.Available != 0)
            .Select(item => $"{item.Name} {item.Available}").ToList();
        return parts.Count == 0 ? "ничего" : string.Join(", ", parts);
    }

    private IEnumerable<(string Name, int Available, int Required)> Compare(Supplies need)
    {
        yield return ("кислород", Oxygen, need.Oxygen);
        yield return ("провизия", Food, need.Food);
        yield return ("детали", Parts, need.Parts);
        yield return ("энергия", Energy, need.Energy);
        yield return ("медикаменты", Medicine, need.Medicine);
    }
}
