namespace SpaceStationSurvival;

/// <summary>Источник случайности. В тестах подменяется заранее заданным.</summary>
public interface IRandomSource
{
    /// <summary>Целое число от min до max включительно.</summary>
    int Next(int min, int max);

    /// <summary>true с вероятностью percent процентов.</summary>
    bool Chance(int percent) => Next(1, 100) <= percent;

    T Pick<T>(IReadOnlyList<T> items) => items[Next(0, items.Count - 1)];
}

/// <summary>
/// Генератор SplitMix64. Собственный, потому что состояние System.Random нельзя сохранить:
/// здесь это одно число, и загруженная партия продолжается так же, как шла бы без сохранения.
/// </summary>
public sealed class GameRandom : IRandomSource
{
    public GameRandom(ulong state) => State = state;

    public ulong State { get; private set; }

    public int Next(int min, int max)
    {
        if (max < min)
        {
            throw new ArgumentException("GameRandom: максимум меньше минимума");
        }

        return min + (int)(NextRaw() % (ulong)(max - min + 1));
    }

    private ulong NextRaw()
    {
        unchecked
        {
            State += 0x9E3779B97F4A7C15UL;
            ulong mixed = State;
            mixed = (mixed ^ (mixed >> 30)) * 0xBF58476D1CE4E5B9UL;
            mixed = (mixed ^ (mixed >> 27)) * 0x94D049BB133111EBUL;
            return mixed ^ (mixed >> 31);
        }
    }
}
