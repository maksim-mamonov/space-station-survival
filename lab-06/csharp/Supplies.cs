namespace SpaceStationLab;

/// <summary>
/// Припасы станции: кислород, провизия, детали, энергия — значимый тип.
/// record struct сам создаёт ==, !=, Equals и GetHashCode по всем полям;
/// арифметика написана вручную: складываются (добыча), вычитаются (расход),
/// умножаются на число (паёк на одного × численность экипажа).
/// </summary>
public readonly record struct Supplies(int Oxygen, int Food = 0, int Parts = 0, int Energy = 0)
{
    // Операторы в C# — статические методы
    public static Supplies operator +(Supplies left, Supplies right) =>
        new(left.Oxygen + right.Oxygen, left.Food + right.Food, left.Parts + right.Parts, left.Energy + right.Energy);

    public static Supplies operator -(Supplies left, Supplies right)
    {
        if (!left.Covers(right))
        {
            throw new ArgumentException("Supplies: вычитается больше, чем есть");
        }

        return new(left.Oxygen - right.Oxygen, left.Food - right.Food, left.Parts - right.Parts,
            left.Energy - right.Energy);
    }

    public static Supplies operator *(Supplies supplies, int count)
    {
        if (count < 0)
        {
            throw new ArgumentException("Supplies: множитель не может быть отрицательным");
        }

        return new(supplies.Oxygen * count, supplies.Food * count, supplies.Parts * count, supplies.Energy * count);
    }

    /// <summary>Чтобы работало и 4 * perPerson.</summary>
    public static Supplies operator *(int count, Supplies supplies) => supplies * count;

    /// <summary>Хватает ли запасов на need: каждого ресурса не меньше, чем нужно.</summary>
    public bool Covers(Supplies need) =>
        Oxygen >= need.Oxygen && Food >= need.Food && Parts >= need.Parts && Energy >= need.Energy;

    public override string ToString() => $"кислород {Oxygen}, провизия {Food}, детали {Parts}, энергия {Energy}";
}
