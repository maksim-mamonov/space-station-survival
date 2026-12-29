#include "crew/expedition.hpp"
#include "station_errors.hpp"
#include <format>

namespace space_station
{

    namespace
    {
        constexpr int MIN_WOUND = 30;
        constexpr int MAX_WOUND = 60;
    }

    const ZoneList& AllZones()
    {
        static const ZoneList zones{ {
            { "Обломки", "детали", { .parts = 4 }, { .food = 2, .parts = 7 }, 20 },
            { "Грузовой контейнер", "провизия, кислород, медикаменты", { .oxygen = 3, .food = 7 },
                { .oxygen = 6, .food = 11, .medicine = 1 }, 30 },
            { "Астероид", "энергия и детали", { .energy = 6 }, { .parts = 2, .energy = 10 }, 35 },
        } };
        return zones;
    }

    const Zone& GetZone(ZoneId id)
    {
        return AllZones().at(static_cast<std::size_t>(id));
    }

    Expedition::Expedition(Survivor& survivor, const Zone& zone)
        : m_survivor{ survivor }
        , m_zone{ zone }
    {
        if (!survivor.IsHealthy())
        {
            throw StationError{ survivor.GetName() + ": в экспедицию идут только здоровые" };
        }
    }

    int Expedition::GetRisk() const
    {
        return m_survivor.HasSkill(Profession::eGuard) ? m_zone.risk / GUARD_RISK_DIVIDER : m_zone.risk;
    }

    Supplies Expedition::Run(IRandomSource& random, Journal& journal)
    {
        // Навык проверяется до вылазки: раненый пилот всё равно успел всё погрузить
        const Supplies loot = RollLoot(random, m_survivor.HasSkill(Profession::ePilot) ? PILOT_LOOT_BONUS : 0);

        if (random.Chance(GetRisk()))
        {
            m_survivor.Wound(random.Next(MIN_WOUND, MAX_WOUND));
            if (!m_survivor.IsAlive())
            {
                journal.Danger(std::format("Экспедиция «{}»: {} не выходит на связь. Выживший погиб.",
                    m_zone.name, m_survivor.GetName()));
                return {};
            }

            journal.Warning(std::format("Экспедиция «{}», {}: возвращение с ранением, добыча: {}.",
                m_zone.name, m_survivor.GetName(), loot.ToString()));
            return loot;
        }

        journal.Good(std::format("Экспедиция «{}», {}: добыча: {}.",
            m_zone.name, m_survivor.GetName(), loot.ToString()));
        return loot;
    }

    Supplies Expedition::RollLoot(IRandomSource& random, int bonus) const
    {
        Supplies loot{};
        for (const auto& [name, value] : RESOURCES)
        {
            const int min = m_zone.minLoot.*value;
            const int max = m_zone.maxLoot.*value;
            if (max > 0)
            {
                // Надбавка пилота идёт только к основным ресурсам зоны
                loot.*value = random.Next(min, max) + (min > 0 ? bonus : 0);
            }
        }
        return loot;
    }

} // namespace space_station
