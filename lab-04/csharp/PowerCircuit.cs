namespace SpaceStationLab;

/// <summary>
/// Энергоконтур — линия питания, к которой подключён отсек.
/// Вложенный объект отсека: на нём видна разница между поверхностной и глубокой копией.
/// </summary>
public class PowerCircuit
{
    public PowerCircuit(string code, int maxLoad)
    {
        Code = code;
        MaxLoad = maxLoad;
    }

    /// <summary>Конструктор копирования: новый контур с теми же параметрами.</summary>
    public PowerCircuit(PowerCircuit other) : this(other.Code, other.MaxLoad)
    {
    }

    public string Code { get; private set; }

    public int MaxLoad { get; }

    public void Rename(string code) => Code = code;

    /// <summary>Отсек передаёт сюда сам себя (this), контур печатает, кто к нему подключён.</summary>
    public void ReportModule(BaseModule module) =>
        Console.WriteLine($"[PowerCircuit {Code}] Подключён отсек: {module.Describe()}");
}
