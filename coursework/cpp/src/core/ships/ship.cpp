#include "ships/ship.hpp"
#include "station_errors.hpp"
#include <utility>

namespace space_station
{

    Ship::Ship(std::string callSign, const GameContext& context)
        : m_callSign{ std::move(callSign) }
        , m_context{ context }
    {
    }

    void Ship::Execute(const ShipAction& action)
    {
        if (m_hasLeft)
        {
            throw StationError{ "«" + m_callSign + "» уже улетел" };
        }

        if (!action.IsAvailable())
        {
            throw StationError{ "действие недоступно: " + *action.blockReason };
        }

        action.execute();
    }

} // namespace space_station
