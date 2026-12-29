#include "supplies.hpp"
#include "station_errors.hpp"
#include <algorithm>
#include <format>

namespace space_station
{

    Supplies& Supplies::operator+=(const Supplies& other)
    {
        for (const auto& [name, value] : RESOURCES)
        {
            this->*value += other.*value;
        }
        return *this;
    }

    Supplies& Supplies::operator-=(const Supplies& other)
    {
        EnsureCovers(other);
        for (const auto& [name, value] : RESOURCES)
        {
            this->*value -= other.*value;
        }
        return *this;
    }

    Supplies& Supplies::operator*=(int count)
    {
        for (const auto& [name, value] : RESOURCES)
        {
            this->*value *= count;
        }
        return *this;
    }

    bool Supplies::Covers(const Supplies& need) const
    {
        return std::ranges::all_of(RESOURCES, [&](const ResourceField& field) {
            return this->*field.value >= need.*field.value;
        });
    }

    void Supplies::EnsureCovers(const Supplies& need) const
    {
        for (const auto& [name, value] : RESOURCES)
        {
            if (this->*value < need.*value)
            {
                throw NotEnoughResource{ name, need.*value, this->*value };
            }
        }
    }

    Supplies Supplies::LimitedTo(const Supplies& limit) const
    {
        Supplies result{};
        for (const auto& [name, value] : RESOURCES)
        {
            result.*value = std::min(this->*value, limit.*value);
        }
        return result;
    }

    int Supplies::Total() const
    {
        int total{ 0 };
        for (const auto& [name, value] : RESOURCES)
        {
            total += this->*value;
        }
        return total;
    }

    std::string Supplies::ToString() const
    {
        std::string text{};
        for (const auto& [name, value] : RESOURCES)
        {
            if (this->*value != 0)
            {
                text += std::format("{}{} {}", text.empty() ? "" : ", ", name, this->*value);
            }
        }
        return text.empty() ? "ничего" : text;
    }

} // namespace space_station
