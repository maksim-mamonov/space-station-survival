namespace SpaceStationLab;

/// <summary>Визит корабля — аналог std::variant: абстрактная запись и по наследнику на вариант.</summary>
public abstract record ShipVisit;

/// <summary>Пираты: чем бьют и сколько припасов забирают.</summary>
public record PirateRaid(int Damage, Supplies Stolen) : ShipVisit;

/// <summary>Торговец: что отдать и что получить.</summary>
public record TradeOffer(Supplies Price, Supplies Goods) : ShipVisit;

/// <summary>Спасательный челнок: сколько энергии нужно для стыковки.</summary>
public record RescueOffer(int EnergyNeeded) : ShipVisit;

public static class VisitResolver
{
    /// <summary>
    /// Чем закончился визит. Полноту switch компилятор не проверяет (в отличие от std::visit),
    /// поэтому нужна ветка по умолчанию.
    /// </summary>
    public static string Resolve(ShipVisit visit, ref Supplies stock)
    {
        switch (visit)
        {
            case PirateRaid raid when stock.Covers(raid.Stolen):
                stock -= raid.Stolen;
                return $"пираты: урон отсеку {raid.Damage}, украдено: {raid.Stolen}";
            case PirateRaid raid:
                return $"пираты: урон отсеку {raid.Damage}, красть нечего";
            case TradeOffer offer when stock.Covers(offer.Price):
                stock = stock - offer.Price + offer.Goods;
                return $"торговец: обмен состоялся, получено: {offer.Goods}";
            case TradeOffer offer:
                return $"торговец: обмен невозможен, нужно: {offer.Price}";
            case RescueOffer offer when stock.Energy >= offer.EnergyNeeded:
                stock -= new Supplies(0, Energy: offer.EnergyNeeded);
                return $"спасатели: стыковка за {offer.EnergyNeeded} ед. энергии, экипаж эвакуирован";
            case RescueOffer offer:
                return $"спасатели: для стыковки не хватает энергии, нужно {offer.EnergyNeeded}";
            default:
                throw new ArgumentOutOfRangeException(nameof(visit));
        }
    }
}
