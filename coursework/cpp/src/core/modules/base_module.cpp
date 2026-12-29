#include "modules/base_module.hpp"
#include "station_errors.hpp"
#include <algorithm>
#include <stdexcept>
#include <utility>

namespace space_station
{

    BaseModule::BaseModule(std::string serial, std::string name)
        : m_serial{ std::move(serial) }
        , m_name{ std::move(name) }
    {
    }

    void BaseModule::TakeDamage(int amount)
    {
        if (amount < 0)
        {
            throw std::invalid_argument{ "TakeDamage: урон не может быть отрицательным" };
        }

        m_durability = std::max(0, m_durability - amount);
        if (m_durability == 0)
        {
            m_isDestroyed = true;
        }
    }

    void BaseModule::Repair(const Survivor& worker)
    {
        const int amount = REPAIR_AMOUNT + (worker.HasSkill(Profession::eEngineer) ? ENGINEER_REPAIR_BONUS : 0);
        m_durability = std::min(MAX_DURABILITY, m_durability + amount);
        if (m_durability == MAX_DURABILITY)
        {
            m_isDestroyed = false;
        }
    }

    void BaseModule::RestoreState(int durability, bool isDestroyed, bool /*isActive*/)
    {
        if (durability < 0 || durability > MAX_DURABILITY || (durability == 0 && !isDestroyed)
            || (durability == MAX_DURABILITY && isDestroyed))
        {
            throw std::invalid_argument{ "BaseModule: недопустимое состояние отсека «" + m_name + "»" };
        }

        m_durability = durability;
        m_isDestroyed = isDestroyed;
    }

    std::strong_ordering BaseModule::operator<=>(const BaseModule& other) const
    {
        if (const auto byDurability = m_durability <=> other.m_durability; byDurability != 0)
        {
            return byDurability;
        }
        return m_serial <=> other.m_serial;
    }

    bool BaseModule::operator==(const BaseModule& other) const
    {
        return m_durability == other.m_durability && m_serial == other.m_serial;
    }

    void BaseModule::EnsureOperational() const
    {
        if (m_isDestroyed)
        {
            throw ModuleDestroyed{ m_name };
        }
    }

    Supplies BaseModule::Produce(const Workers& /*workers*/) const
    {
        return {};
    }

} // namespace space_station
