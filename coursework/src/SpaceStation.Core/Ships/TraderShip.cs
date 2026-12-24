namespace SpaceStationSurvival;

/// <summary>Обмен: что отдать и что получить.</summary>
public sealed record TradeOffer(Supplies Price, Supplies Goods)
{
    public override string ToString() => $"отдать: {Price}, получить: {Goods}";
}

/// <summary>Торговец: каждое предложение действует один раз за визит.</summary>
public sealed class TraderShip : Ship
{
    public const int OffersPerVisit = 3;

    private static readonly TradeOffer[] Catalog =
    {
        new(new(Parts: 4), new(Food: 9)),
        new(new(Parts: 4), new(Energy: 9)),
        new(new(Food: 7), new(Parts: 5)),
        new(new(Food: 6), new(Medicine: 2)),
        new(new(Energy: 6), new(Oxygen: 12)),
        new(new(Energy: 5), new(Medicine: 2)),
        new(new(Oxygen: 9), new(Energy: 8)),
    };

    private readonly List<TradeOffer> _offers;

    public TraderShip(string callSign, IEnumerable<TradeOffer> offers, GameContext context) : base(callSign, context) =>
        _offers = offers.ToList();

    public override string Kind => "торговец";

    public override string Greeting => "Привет, станция! Меняю товар на товар, в долг не даю.";

    public static List<TradeOffer> RollOffers(IRandomSource random)
    {
        List<TradeOffer> rest = Catalog.ToList();
        var offers = new List<TradeOffer>();
        while (offers.Count < OffersPerVisit)
        {
            TradeOffer offer = random.Pick(rest);
            rest.Remove(offer);
            offers.Add(offer);
        }

        return offers;
    }

    public override IReadOnlyList<ShipAction> GetActions() =>
        _offers
            .Select(offer => new ShipAction($"Обмен — {offer}", () => Trade(offer),
                Station.Stock.Covers(offer.Price) ? null : "нечем платить"))
            .Append(new ShipAction("Отпустить торговца", SayGoodbye))
            .ToList();

    private void Trade(TradeOffer offer)
    {
        Station.Spend(offer.Price);
        Station.Receive(offer.Goods);
        _offers.Remove(offer);
        Context.Journal.Good($"Обмен с «{CallSign}»: отдано: {offer.Price}, получено: {offer.Goods}.");
        if (_offers.Count == 0)
        {
            SayGoodbye();
        }
    }

    private void SayGoodbye()
    {
        Context.Journal.Info($"Торговец «{CallSign}» улетел.");
        Leave();
    }
}
