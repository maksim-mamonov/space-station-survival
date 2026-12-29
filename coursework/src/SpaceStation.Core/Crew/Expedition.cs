namespace SpaceStationSurvival;

/// <summary>Место вылазки: диапазон добычи и риск ранения в процентах.</summary>
public sealed record Zone(string Name, string Description, Supplies MinLoot, Supplies MaxLoot, int Risk)
{
    /// <summary>Зон всегда три, поэтому массив.</summary>
    public static IReadOnlyList<Zone> All { get; } = new Zone[]
    {
        new("Обломки", "детали", new(Parts: 4), new(Food: 2, Parts: 7), 20),
        new("Грузовой контейнер", "провизия, кислород, медикаменты",
            new(Oxygen: 3, Food: 7), new(Oxygen: 6, Food: 11, Medicine: 1), 30),
        new("Астероид", "энергия и детали", new(Energy: 6), new(Parts: 2, Energy: 10), 35),
    };
}

/// <summary>Вылазка: ровно один выживший, уходит и возвращается в те же сутки.</summary>
public sealed class Expedition
{
    public const int PilotLootBonus = 2;
    public const int GuardRiskDivider = 2;
    private const int MinWound = 30;
    private const int MaxWound = 60;

    public Expedition(Survivor survivor, Zone zone)
    {
        if (!survivor.IsHealthy)
        {
            throw new StationException($"{survivor.Name}: в экспедицию идут только здоровые");
        }

        Survivor = survivor;
        Zone = zone;
    }

    public Survivor Survivor { get; }

    public Zone Zone { get; }

    /// <summary>Охранник вдвое реже получает раны.</summary>
    public int Risk => Survivor.HasSkill(Profession.Guard) ? Zone.Risk / GuardRiskDivider : Zone.Risk;

    /// <summary>Вернувшись, выживший приносит добычу. Погибший не приносит ничего.</summary>
    public Supplies Run(IRandomSource random, Journal journal)
    {
        // Навык проверяется до вылазки: раненый пилот всё равно успел всё погрузить
        Supplies loot = RollLoot(random, Survivor.HasSkill(Profession.Pilot) ? PilotLootBonus : 0);

        if (random.Chance(Risk))
        {
            Survivor.Wound(random.Next(MinWound, MaxWound));
            if (!Survivor.IsAlive)
            {
                journal.Danger($"Экспедиция «{Zone.Name}»: {Survivor.Name} не выходит на связь. Выживший погиб.");
                return default;
            }

            journal.Warning($"Экспедиция «{Zone.Name}», {Survivor.Name}: возвращение с ранением, добыча: {loot}.");
            return loot;
        }

        journal.Good($"Экспедиция «{Zone.Name}», {Survivor.Name}: добыча: {loot}.");
        return loot;
    }

    private Supplies RollLoot(IRandomSource random, int bonus)
    {
        // Надбавка пилота идёт только к тем ресурсам, которые в зоне есть
        int Roll(int min, int max) => max == 0 ? 0 : random.Next(min, max) + (min > 0 ? bonus : 0);

        return new Supplies(
            Roll(Zone.MinLoot.Oxygen, Zone.MaxLoot.Oxygen),
            Roll(Zone.MinLoot.Food, Zone.MaxLoot.Food),
            Roll(Zone.MinLoot.Parts, Zone.MaxLoot.Parts),
            Roll(Zone.MinLoot.Energy, Zone.MaxLoot.Energy),
            Roll(Zone.MinLoot.Medicine, Zone.MaxLoot.Medicine));
    }
}
