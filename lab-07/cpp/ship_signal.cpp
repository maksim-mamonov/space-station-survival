#include "ship_signal.hpp"

namespace space_station
{

    ShipSignal ParseShipSignal(const std::string& raw)
    {
        ShipSignal signal{};

        const std::size_t first = raw.find('|');
        if (first == std::string::npos)
        {
            signal.kind = "UNKNOWN";
            signal.callSign = raw;
            return signal;
        }

        const std::size_t second = raw.find('|', first + 1);
        signal.kind = raw.substr(0, first);
        if (second == std::string::npos)
        {
            signal.callSign = raw.substr(first + 1);
            return signal;
        }

        signal.callSign = raw.substr(first + 1, second - first - 1);
        signal.demand = raw.substr(second + 1);
        return signal;
    }

    std::ostream& operator<<(std::ostream& out, const ShipSignal& signal)
    {
        return out << DescribeShipKind(signal.kind) << " «" << signal.callSign << "»";
    }

    std::string DescribeShipKind(const std::string& kind)
    {
        if (kind == "PIRATE")
        {
            return "пиратский челнок";
        }
        if (kind == "TRADER")
        {
            return "торговец";
        }
        if (kind == "RESCUE")
        {
            return "спасательный челнок";
        }
        return "неопознанное судно";
    }

    std::string BuildReply(const ShipSignal& signal, std::string_view stationName)
    {
        std::string reply = "Станция «" + std::string{ stationName } + "» вызывает «" + signal.callSign + "»: ";

        if (signal.kind == "PIRATE")
        {
            reply += "требование «" + signal.demand + "» отклонено, поднимаем щиты.";
        }
        else if (signal.kind == "RESCUE")
        {
            reply += "готовы передать «" + signal.demand + "» для стыковки.";
        }
        else if (signal.kind == "TRADER")
        {
            reply += "запрос на «" + signal.demand + "» принят, проверяем склад.";
        }
        else
        {
            reply += "назовите себя.";
        }
        return reply;
    }

} // namespace space_station
