namespace SpaceStationSurvival;

public static class Program
{
    private const ulong DefaultDemoSeed = 7;

    /// <summary>Без аргументов — игра; «--demo [число]» — показательная партия с этим зерном случайности.</summary>
    public static void Main(string[] args)
    {
        var terminal = new Terminal();
        var game = new Game(terminal, new GameStorage(GameStorage.DefaultFolder));
        try
        {
            if (args.Length > 0 && args[0] == "--demo")
            {
                game.PlayDemo(args.Length > 1 && ulong.TryParse(args[1], out ulong seed) ? seed : DefaultDemoSeed);
                return;
            }

            game.ShowMainMenu();
        }
        catch (InputClosedException)
        {
            terminal.Line("\n  Ввод закрыт, игра завершена.");
        }
    }
}
