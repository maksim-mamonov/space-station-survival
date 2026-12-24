namespace SpaceStationSurvival.Tests;

/// <summary>Небольшой запускатель проверок: внешние пакеты для сборки проекта не нужны.</summary>
public sealed class TestRunner
{
    private int _passed;
    private int _failed;

    public bool AllPassed => _failed == 0;

    public void Run(string name, Action test)
    {
        try
        {
            test();
            _passed++;
            Console.WriteLine($"  [ок]     {name}");
        }
        catch (Exception error)
        {
            _failed++;
            Console.WriteLine($"  [ОШИБКА] {name}: {error.Message}");
        }
    }

    public void PrintSummary() => Console.WriteLine($"\nПройдено: {_passed}, ошибок: {_failed}");
}

public static class Check
{
    public static void Equal<T>(T expected, T actual, string what)
    {
        if (!EqualityComparer<T>.Default.Equals(expected, actual))
        {
            throw new InvalidOperationException($"{what}: ожидалось {expected}, получено {actual}");
        }
    }

    public static void True(bool condition, string what) => Equal(true, condition, what);

    public static void Throws<TException>(Action action, string what) where TException : Exception
    {
        try
        {
            action();
        }
        catch (TException)
        {
            return;
        }

        throw new InvalidOperationException($"{what}: ожидалось исключение {typeof(TException).Name}");
    }
}

/// <summary>Вместо случайности — один и тот же ответ: минимум или максимум диапазона.</summary>
public sealed class FixedRandom : IRandomSource
{
    private readonly bool _alwaysMax;

    public FixedRandom(bool alwaysMax) => _alwaysMax = alwaysMax;

    public int Next(int min, int max) => _alwaysMax ? max : min;
}
