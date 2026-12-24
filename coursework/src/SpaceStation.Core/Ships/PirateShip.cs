namespace SpaceStationSurvival;

/// <summary>Пиратский челнок: бьёт по отсеку и забирает провизию, если его не остановить.</summary>
public sealed class PirateShip : Ship
{
    private const int StolenFood = 8;
    private const int BribeFood = 6;

    public PirateShip(string callSign, int strength, GameContext context) : base(callSign, context) =>
        Strength = strength;

    public int Strength { get; }

    public override string Kind => "пиратский челнок";

    public override string Greeting => $"Отдавайте провизию, или откроем огонь! (сила атаки {Strength})";

    public override IReadOnlyList<ShipAction> GetActions()
    {
        var bribe = new Supplies(Food: BribeFood);
        return new List<ShipAction>
        {
            new($"Поднять щит ({Station.Defense.ActivationCost} энергии, выдержит {ShieldPower()})", Defend),
            new($"Откупиться ({bribe})", () => PayBribe(bribe),
                Station.Stock.Covers(bribe) ? null : "не хватает провизии"),
            new("Не сопротивляться", () => Attack(0)),
        };
    }

    private int ShieldPower() =>
        DefenseModule.ShieldStrength + (Station.HasSkilled(Profession.Guard) ? DefenseModule.GuardBonus : 0);

    /// <summary>
    /// Поднять щит можно попробовать всегда. Если энергии нет или отсек разрушен,
    /// защита не срабатывает и пираты бьют в полную силу.
    /// </summary>
    private void Defend()
    {
        try
        {
            Station.Defense.Activate(Station);
        }
        catch (StationException error)
        {
            Context.Journal.Danger($"Защита не сработала: {error.Message}.");
            Attack(0);
            return;
        }

        int power = ShieldPower();
        if (power >= Strength)
        {
            Context.Journal.Good($"Щит выдержал атаку «{CallSign}», пираты отступили.");
            Leave();
            return;
        }

        Attack(power);
    }

    private void PayBribe(Supplies bribe)
    {
        Station.Spend(bribe);
        Context.Journal.Warning($"«{CallSign}» получил откуп: {bribe}, и улетел.");
        Leave();
    }

    private void Attack(int absorbed)
    {
        List<BaseModule> targets = Station.Modules.Where(module => !module.IsDestroyed).ToList();
        int damage = Strength - absorbed;
        if (targets.Count > 0)
        {
            BaseModule target = Context.Random.Pick(targets);
            target.TakeDamage(damage);
            Context.Journal.Danger($"«{CallSign}» обстрелял отсек «{target.Name}»: −{damage}% прочности.");
            if (target.IsDestroyed)
            {
                Context.Journal.Danger($"Отсек «{target.Name}» разрушен.");
            }
        }

        if (absorbed == 0)
        {
            Supplies stolen = Station.TakeUpTo(new Supplies(Food: StolenFood));
            Context.Journal.Danger(stolen.IsEmpty ? "Красть пиратам было нечего." : $"Украдено: {stolen}.");
        }

        Leave();
    }
}
