namespace SpaceStationSurvival;

/// <summary>Система, которую можно включать и выключать. Умеют это не все отсеки.</summary>
public interface IActivatable
{
    bool IsActive { get; }

    /// <summary>Энергии на само включение (кроме суточного потребления).</summary>
    int ActivationCost { get; }

    /// <summary>Бросает <see cref="ModuleDestroyedException"/> или <see cref="NotEnoughResourceException"/>.</summary>
    void Activate(SpaceStation station);

    void Deactivate();
}
