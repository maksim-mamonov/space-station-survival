#pragma once

#include <ostream>
#include <string>

namespace space_station
{

    enum class Status
    {
        eHealthy,
        eWounded,
        eDead,
    };

    // Выживший: простая структура данных, правила к ней применяют алгоритмы
    struct Survivor
    {
        static constexpr int MAX_HEALTH = 100;

        std::string name{};
        std::string profession{};
        int health{ MAX_HEALTH };
        Status status{ Status::eHealthy };
    };

    [[nodiscard]] std::string DescribeStatus(Status status);

    std::ostream& operator<<(std::ostream& out, const Survivor& survivor);

} // namespace space_station
