namespace SpaceStationSurvival;

/// <summary>Спасательный челнок: за энергию на стыковку забирает всех живых — это победа.</summary>
public sealed class RescueShuttle : Ship
{
    public RescueShuttle(string callSign, int energyNeeded, GameContext context) : base(callSign, context) =>
        EnergyNeeded = energyNeeded;

    public int EnergyNeeded { get; }

    public override string Kind => "спасательный челнок";

    public override string Greeting => $"Готовы забрать экипаж. Для стыковки нужно {EnergyNeeded} энергии.";

    public override IReadOnlyList<ShipAction> GetActions()
    {
        var cost = new Supplies(Energy: EnergyNeeded);
        return new List<ShipAction>
        {
            new($"Передать {EnergyNeeded} энергии и эвакуироваться", () => Dock(cost),
                Station.Stock.Covers(cost) ? null : $"в наличии {Station.Stock.Energy}"),
            new("Попросить вернуться позже", Postpone),
        };
    }

    private void Dock(Supplies cost)
    {
        Station.Spend(cost);
        Station.Evacuate();
        Context.Journal.Good($"Стыковка с «{CallSign}» успешна, все живые перешли на борт.");
        Leave();
    }

    private void Postpone()
    {
        Context.Journal.Info($"«{CallSign}» ушёл на новый круг и вернётся позже.");
        Leave();
    }
}
