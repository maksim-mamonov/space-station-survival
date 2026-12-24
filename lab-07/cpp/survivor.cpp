#include "survivor.hpp"

namespace space_station
{

    std::string DescribeStatus(Status status)
    {
        switch (status)
        {
        case Status::eHealthy:
            return "здоров";
        case Status::eWounded:
            return "ранен";
        case Status::eDead:
            return "погиб";
        }
        return "неизвестно";
    }

    std::ostream& operator<<(std::ostream& out, const Survivor& survivor)
    {
        return out << survivor.name << " (" << survivor.profession << ", здоровье " << survivor.health << ", "
            << DescribeStatus(survivor.status) << ")";
    }

} // namespace space_station
