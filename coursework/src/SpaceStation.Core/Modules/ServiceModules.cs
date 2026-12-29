namespace SpaceStationSurvival;

/// <summary>Медотсек: лечит раненых, тратя по единице медикаментов.</summary>
public sealed class MedicalModule : BaseModule
{
    public const int HealAmount = 25;
    public const int DoctorBonus = 20;
    public static readonly Supplies TreatmentCost = new(Medicine: 1);

    public MedicalModule(string serial) : base(serial, "Медотсек")
    {
    }

    public override int EnergyUsage => 0;

    public override string Purpose => "лечение раненых";

    /// <summary>«Ранен» → «Здоров». Здоровый врач на станции лечит лучше.</summary>
    public void Treat(Survivor patient, bool hasDoctor)
    {
        EnsureOperational();
        patient.Cure(HealAmount + (hasDoctor ? DoctorBonus : 0));
    }
}

/// <summary>Защитный отсек: щит поднимают при атаке пиратов, к концу суток он опускается.</summary>
public sealed class DefenseModule : BaseModule, IActivatable
{
    public const int ShieldStrength = 25;
    public const int GuardBonus = 10;

    public DefenseModule(string serial) : base(serial, "Защитный отсек")
    {
    }

    public bool IsActive { get; private set; }

    public int ActivationCost => 5;

    public override int EnergyUsage => 0;

    public override string Purpose => "щит от пиратов";

    public void Activate(SpaceStation station)
    {
        EnsureOperational();
        station.Spend(new Supplies(Energy: ActivationCost));
        IsActive = true;
    }

    public void Deactivate() => IsActive = false;
}

/// <summary>Склад: задаёт, сколько припасов каждого вида помещается на станции.</summary>
public sealed class StorageModule : BaseModule
{
    public const int FullCapacity = 60;
    public const int EmergencyCapacity = 25;

    public StorageModule(string serial) : base(serial, "Склад")
    {
    }

    public int Capacity => IsDestroyed ? EmergencyCapacity : FullCapacity;

    public override int EnergyUsage => 0;

    public override string Purpose => $"до {Capacity} ед. каждого ресурса";
}
