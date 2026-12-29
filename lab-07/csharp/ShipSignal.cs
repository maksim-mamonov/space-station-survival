namespace SpaceStationLab;

/// <summary>
/// Радиосигнал корабля «ТИП|Позывной|Требование». record сравнивается по содержимому,
/// поэтому сигнал можно искать в LinkedList методом Find.
/// </summary>
public record ShipSignal(string Kind, string CallSign, string Demand)
{
    public static ShipSignal Parse(string raw)
    {
        string[] parts = raw.Split('|', 3);
        return parts.Length < 2
            ? new ShipSignal("UNKNOWN", raw, "")
            : new ShipSignal(parts[0], parts[1], parts.Length == 3 ? parts[2] : "");
    }

    private string KindName => Kind switch
    {
        "PIRATE" => "пиратский челнок",
        "TRADER" => "торговец",
        "RESCUE" => "спасательный челнок",
        _ => "неопознанное судно",
    };

    public override string ToString() => $"{KindName} «{CallSign}»";
}
