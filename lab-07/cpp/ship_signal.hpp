#pragma once

#include <ostream>
#include <string>
#include <string_view>

namespace space_station
{

    // Радиосигнал подлетающего корабля в формате «ТИП|Позывной|Требование»,
    // например «PIRATE|Чёрная комета|провизия».
    struct ShipSignal
    {
        std::string kind{};
        std::string callSign{};
        std::string demand{};

        // Равенство всех полей: нужно std::find и std::erase
        bool operator==(const ShipSignal& other) const = default;
    };

    std::ostream& operator<<(std::ostream& out, const ShipSignal& signal);

    // Разбор сигнала: поиск разделителей (find) и выделение частей (substr)
    [[nodiscard]] ShipSignal ParseShipSignal(const std::string& raw);

    // Сравнение строк: тип корабля по коду из сигнала
    [[nodiscard]] std::string DescribeShipKind(const std::string& kind);

    // Конкатенация: ответ станции кораблю
    [[nodiscard]] std::string BuildReply(const ShipSignal& signal, std::string_view stationName);

} // namespace space_station
