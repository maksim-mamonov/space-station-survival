namespace SpaceStationSurvival;

/// <summary>
/// Производственный отсек: базовая выработка, прибавка за каждого работника
/// и ещё одна — за специалиста. Наследники задают только числа и ресурс.
/// </summary>
public abstract class ProductionModule : BaseModule
{
    protected ProductionModule(string serial, string name) : base(serial, name)
    {
    }

    public override bool AcceptsWorkers => true;

    public abstract Profession Specialist { get; }

    protected abstract Supplies BaseOutput { get; }

    protected abstract Supplies PerWorker { get; }

    protected abstract Supplies SpecialistBonus { get; }

    protected override Supplies Produce(IReadOnlyCollection<Survivor> workers) =>
        BaseOutput + PerWorker * workers.Count
        + SpecialistBonus * workers.Count(worker => worker.HasSkill(Specialist));
}

/// <summary>Реактор: даёт энергию, сам её не потребляет.</summary>
public sealed class ReactorModule : ProductionModule
{
    public ReactorModule(string serial) : base(serial, "Реактор")
    {
    }

    public override int EnergyUsage => 0;

    public override string Purpose => "энергия";

    public override Profession Specialist => Profession.Engineer;

    protected override Supplies BaseOutput => new(Energy: 4);

    protected override Supplies PerWorker => new(Energy: 2);

    protected override Supplies SpecialistBonus => new(Energy: 1);
}

/// <summary>Жизнеобеспечение: кислород. Можно выключить, чтобы сберечь энергию.</summary>
public sealed class LifeSupportModule : ProductionModule, IActivatable
{
    public LifeSupportModule(string serial) : base(serial, "Жизнеобеспечение")
    {
    }

    public bool IsActive { get; private set; } = true;

    public int ActivationCost => 0;

    public override int EnergyUsage => 3;

    public override string Purpose => "кислород";

    public override Profession Specialist => Profession.Engineer;

    public override bool IsRunning => base.IsRunning && IsActive;

    protected override Supplies BaseOutput => new(Oxygen: 3);

    protected override Supplies PerWorker => new(Oxygen: 3);

    protected override Supplies SpecialistBonus => new(Oxygen: 1);

    public void Activate(SpaceStation station)
    {
        EnsureOperational();
        IsActive = true;
    }

    public void Deactivate() => IsActive = false;

    internal override void RestoreState(int durability, bool isDestroyed, bool isActive)
    {
        base.RestoreState(durability, isDestroyed, isActive);
        IsActive = isActive;
    }
}

/// <summary>Оранжерея: провизия.</summary>
public sealed class GreenhouseModule : ProductionModule
{
    public GreenhouseModule(string serial) : base(serial, "Оранжерея")
    {
    }

    public override int EnergyUsage => 1;

    public override string Purpose => "провизия";

    public override Profession Specialist => Profession.Botanist;

    protected override Supplies BaseOutput => new(Food: 2);

    protected override Supplies PerWorker => new(Food: 3);

    protected override Supplies SpecialistBonus => new(Food: 1);
}
