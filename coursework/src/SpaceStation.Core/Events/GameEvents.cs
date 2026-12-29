namespace SpaceStationSurvival;

/// <summary>Случайное происшествие в начале суток.</summary>
public abstract class GameEvent
{
    /// <summary>Чем больше вес, тем чаще событие.</summary>
    public abstract int Weight { get; }

    public abstract bool IsBad { get; }

    public virtual bool CanHappen(SpaceStation station) => true;

    public abstract void Apply(GameContext context);

    protected static void DamageModule(GameContext context, BaseModule module, int damage)
    {
        module.TakeDamage(damage);
        context.Journal.Danger(module.IsDestroyed
            ? $"Отсек «{module.Name}» разрушен."
            : $"Отсек «{module.Name}»: −{damage}% прочности.");
    }
}

/// <summary>Метеоритный дождь: урон двум отсекам.</summary>
public sealed class MeteorShower : GameEvent
{
    public override int Weight => 20;

    public override bool IsBad => true;

    public override bool CanHappen(SpaceStation station) => station.Modules.Count(module => !module.IsDestroyed) >= 2;

    public override void Apply(GameContext context)
    {
        context.Journal.Danger("Метеоритный дождь!");
        List<BaseModule> targets = context.Station.Modules.Where(module => !module.IsDestroyed).ToList();
        BaseModule first = context.Random.Pick(targets);
        targets.Remove(first);
        DamageModule(context, first, context.Random.Next(18, 35));
        DamageModule(context, context.Random.Pick(targets), context.Random.Next(10, 25));
    }
}

/// <summary>Взрыв в отсеке: урон отсеку, а кто-то из экипажа ранен.</summary>
public sealed class Explosion : GameEvent
{
    public override int Weight => 16;

    public override bool IsBad => true;

    public override bool CanHappen(SpaceStation station) =>
        station.Modules.Any(module => !module.IsDestroyed) && station.Alive.Any();

    public override void Apply(GameContext context)
    {
        BaseModule module = context.Random.Pick(context.Station.Modules.Where(item => !item.IsDestroyed).ToList());
        context.Journal.Danger($"Взрыв в отсеке «{module.Name}»!");
        DamageModule(context, module, context.Random.Next(20, 40));

        // Пострадал тот, кто там работает; если отсек пуст — случайный член экипажа
        List<Survivor> nearby = context.Station.WorkersOf(module);
        Survivor victim = context.Random.Pick(nearby.Count > 0 ? nearby : context.Station.Alive.ToList());
        victim.Wound(context.Random.Next(25, 55));
        context.Journal.Danger(victim.IsAlive ? $"{victim.Name}: ранение." : $"{victim.Name}: гибель при взрыве.");
    }
}

/// <summary>Вспышка болезни: заболевшему нужен медотсек. Здоровый врач замечает её раньше.</summary>
public sealed class Illness : GameEvent
{
    public override int Weight => 14;

    public override bool IsBad => true;

    public override bool CanHappen(SpaceStation station) => station.Alive.Any(survivor => survivor.IsHealthy);

    public override void Apply(GameContext context)
    {
        int damage = context.Random.Next(20, 40);
        if (context.Station.HasSkilled(Profession.Doctor))
        {
            damage /= 2;
        }

        Survivor victim = context.Random.Pick(context.Station.Alive.Where(survivor => survivor.IsHealthy).ToList());
        victim.Wound(damage);
        context.Journal.Danger(victim.IsAlive
            ? $"{victim.Name}: болезнь, нужно лечение в медотсеке."
            : $"{victim.Name}: смерть от болезни.");
    }
}

/// <summary>Утечка кислорода.</summary>
public sealed class OxygenLeak : GameEvent
{
    public override int Weight => 16;

    public override bool IsBad => true;

    public override bool CanHappen(SpaceStation station) => station.Stock.Oxygen > 0;

    public override void Apply(GameContext context)
    {
        Supplies lost = context.Station.TakeUpTo(new Supplies(Oxygen: context.Random.Next(4, 9)));
        context.Journal.Danger($"Утечка! Потеряно: {lost}.");
    }
}

/// <summary>Солнечная вспышка разряжает накопители.</summary>
public sealed class SolarFlare : GameEvent
{
    public override int Weight => 14;

    public override bool IsBad => true;

    public override bool CanHappen(SpaceStation station) => station.Stock.Energy > 0;

    public override void Apply(GameContext context)
    {
        Supplies lost = context.Station.TakeUpTo(new Supplies(Energy: context.Random.Next(3, 7)));
        context.Journal.Warning($"Солнечная вспышка, накопители разряжены: {lost}.");
    }
}

/// <summary>К станции прибило контейнер с припасами.</summary>
public sealed class DriftingCache : GameEvent
{
    public override int Weight => 18;

    public override bool IsBad => false;

    public override void Apply(GameContext context)
    {
        var found = new Supplies(
            Oxygen: context.Random.Next(0, 5), Food: context.Random.Next(2, 6), Parts: context.Random.Next(0, 3),
            Medicine: context.Random.Next(0, 1));
        context.Station.Receive(found);
        context.Journal.Good($"К станции прибило контейнер: {found}.");
    }
}

/// <summary>Спокойная ночь: экипаж восстанавливает силы.</summary>
public sealed class QuietNight : GameEvent
{
    private const int HealAmount = 5;

    public override int Weight => 16;

    public override bool IsBad => false;

    public override void Apply(GameContext context)
    {
        foreach (Survivor survivor in context.Station.Alive)
        {
            survivor.Heal(HealAmount);
        }

        context.Journal.Good($"Спокойная ночь, экипаж отдохнул: +{HealAmount} здоровья каждому.");
    }
}
