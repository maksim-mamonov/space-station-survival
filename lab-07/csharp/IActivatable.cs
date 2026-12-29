namespace SpaceStationLab;

/// <summary>
/// Контракт «система, которую можно включить». Включение тратит энергию станции.
/// Умеют это не все отсеки: склад пассивен, его включать незачем.
/// </summary>
public interface IActivatable
{
    string SystemName { get; }

    bool IsActive { get; }

    /// <summary>Сколько энергии нужно на включение.</summary>
    int ActivationCost { get; }

    /// <summary>
    /// Включить систему, списав энергию со станции. Бросает <see cref="NotEnoughResourceException"/>,
    /// если энергии мало, и <see cref="ModuleDestroyedException"/>, если отсек разрушен.
    /// </summary>
    void Activate(ref int stationEnergy);

    void Deactivate();
}
