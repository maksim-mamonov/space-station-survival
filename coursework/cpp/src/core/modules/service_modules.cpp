#include "modules/service_modules.hpp"
#include "space_station.hpp"
#include <format>
#include <utility>

namespace space_station
{

    MedicalModule::MedicalModule(std::string serial)
        : BaseModule{ std::move(serial), "Медотсек" }
    {
    }

    void MedicalModule::Treat(Survivor& patient, bool hasDoctor) const
    {
        EnsureOperational();
        patient.Cure(HEAL_AMOUNT + (hasDoctor ? DOCTOR_BONUS : 0));
    }

    DefenseModule::DefenseModule(std::string serial)
        : BaseModule{ std::move(serial), "Защитный отсек" }
    {
    }

    void DefenseModule::Activate(SpaceStation& station)
    {
        EnsureOperational();
        station.Spend({ .energy = GetActivationCost() });
        m_isActive = true;
    }

    StorageModule::StorageModule(std::string serial)
        : BaseModule{ std::move(serial), "Склад" }
    {
    }

    std::string StorageModule::GetPurpose() const
    {
        return std::format("до {} ед. каждого ресурса", GetCapacity());
    }

} // namespace space_station
