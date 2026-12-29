using System.Numerics;

namespace SpaceStationLab;

public static class Reserve
{
    /// <summary>
    /// На сколько полных суток хватит запаса. Обобщённая арифметика (.NET 7+):
    /// ограничение INumber&lt;T&gt; разрешает операторы /, &lt;= и константы T.Zero для любого числового типа.
    /// </summary>
    public static int DaysLeft<T>(T stock, T dailyUsage) where T : INumber<T>
    {
        if (dailyUsage <= T.Zero)
        {
            throw new ArgumentException("DaysLeft: суточный расход должен быть положительным");
        }

        if (stock <= T.Zero)
        {
            return 0;
        }

        return int.CreateTruncating(stock / dailyUsage);
    }
}
