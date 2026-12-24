namespace SpaceStationSurvival;

/// <summary>Всё, на что корабль или событие может повлиять.</summary>
public sealed record GameContext(SpaceStation Station, IRandomSource Random, Journal Journal);

/// <summary>
/// Действие игрока при встрече с кораблём. Что именно произойдёт, задаёт лямбда,
/// поэтому интерфейсу не нужно знать виды кораблей.
/// </summary>
/// <param name="BlockReason">Почему действие недоступно; null — доступно.</param>
public sealed record ShipAction(string Title, Action Execute, string? BlockReason = null)
{
    public bool IsAvailable => BlockReason is null;
}

/// <summary>Корабль у станции. Каждый вид сам предлагает игроку свои действия.</summary>
public abstract class Ship
{
    protected Ship(string callSign, GameContext context)
    {
        CallSign = callSign;
        Context = context;
    }

    public string CallSign { get; }

    public abstract string Kind { get; }

    public abstract string Greeting { get; }

    /// <summary>Визит окончен, корабль улетел.</summary>
    public bool HasLeft { get; private set; }

    protected GameContext Context { get; }

    protected SpaceStation Station => Context.Station;

    public abstract IReadOnlyList<ShipAction> GetActions();

    public void Execute(ShipAction action)
    {
        if (HasLeft)
        {
            throw new StationException($"«{CallSign}» уже улетел");
        }

        if (!action.IsAvailable)
        {
            throw new StationException($"действие недоступно: {action.BlockReason}");
        }

        action.Execute();
    }

    protected void Leave() => HasLeft = true;
}
