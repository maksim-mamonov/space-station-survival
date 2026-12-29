#include "expedition.hpp"
#include <numeric>

namespace space_station
{

    const std::array<Supplies, ZONE_COUNT>& ZoneLoot()
    {
        // кислород, провизия, детали, энергия
        static const std::array<Supplies, ZONE_COUNT> loot{
            Supplies{ 0, 2, 6, 0 },  // обломки: в основном детали
            Supplies{ 5, 10, 1, 0 }, // грузовой контейнер: провизия
            Supplies{ 0, 0, 3, 8 },  // астероид: руда и топливо
        };
        return loot;
    }

    const Supplies& LootOf(Zone zone)
    {
        return ZoneLoot()[static_cast<std::size_t>(zone)];
    }

    Supplies TotalSupplies(std::span<const Supplies> amounts)
    {
        return std::accumulate(amounts.begin(), amounts.end(), Supplies{}); // operator+ из ЛР 6
    }

    void LootLog::Add(const std::string& name, const Supplies& loot)
    {
        m_byName[name] += loot; // нет записи — создаётся Supplies{}, затем +=
    }

    bool LootLog::Contains(const std::string& name) const
    {
        return m_byName.contains(name);
    }

} // namespace space_station
