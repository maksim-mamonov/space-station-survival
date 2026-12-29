#pragma once

#include "crew/survivor.hpp"
#include "game_random.hpp"
#include "journal.hpp"
#include "supplies.hpp"
#include <array>
#include <string>

namespace space_station
{

    // Место вылазки: диапазон добычи и риск ранения в процентах
    struct Zone
    {
        std::string name{};
        std::string description{};
        Supplies minLoot{};
        Supplies maxLoot{};
        int risk{ 0 };
    };

    enum class ZoneId
    {
        eDebris,
        eCargo,
        eAsteroid,
        eCount,
    };

    using ZoneList = std::array<Zone, static_cast<std::size_t>(ZoneId::eCount)>;

    // Зон всегда три, поэтому std::array
    [[nodiscard]] const ZoneList& AllZones();
    [[nodiscard]] const Zone& GetZone(ZoneId id);

    // Вылазка: ровно один выживший, уходит и возвращается в те же сутки
    class Expedition
    {
    private:
        Survivor& m_survivor;
        const Zone& m_zone;

    public:
        static constexpr int PILOT_LOOT_BONUS = 2;
        static constexpr int GUARD_RISK_DIVIDER = 2;

        // StationError, если выживший не здоров
        Expedition(Survivor& survivor, const Zone& zone);

        // Охранник вдвое реже получает раны
        [[nodiscard]] int GetRisk() const;

        // Вернувшись, выживший приносит добычу. Погибший не приносит ничего.
        Supplies Run(IRandomSource& random, Journal& journal);

    private:
        [[nodiscard]] Supplies RollLoot(IRandomSource& random, int bonus) const;
    };

} // namespace space_station
