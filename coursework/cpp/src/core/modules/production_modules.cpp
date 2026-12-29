#include "modules/production_modules.hpp"
#include <algorithm>
#include <utility>

namespace space_station
{

    Supplies ProductionModule::Produce(const Workers& workers) const
    {
        const auto specialists = std::ranges::count_if(workers, [this](const Survivor* worker) {
            return worker->HasSkill(GetSpecialist());
        });
        return BaseOutput() + PerWorker() * static_cast<int>(workers.size())
            + SpecialistBonus() * static_cast<int>(specialists);
    }

    ReactorModule::ReactorModule(std::string serial)
        : ProductionModule{ std::move(serial), "Реактор" }
    {
    }

    LifeSupportModule::LifeSupportModule(std::string serial)
        : ProductionModule{ std::move(serial), "Жизнеобеспечение" }
    {
    }

    void LifeSupportModule::Activate(SpaceStation& /*station*/)
    {
        EnsureOperational();
        m_isActive = true;
    }

    void LifeSupportModule::RestoreState(int durability, bool isDestroyed, bool isActive)
    {
        BaseModule::RestoreState(durability, isDestroyed, isActive);
        m_isActive = isActive;
    }

    GreenhouseModule::GreenhouseModule(std::string serial)
        : ProductionModule{ std::move(serial), "Оранжерея" }
    {
    }

} // namespace space_station
