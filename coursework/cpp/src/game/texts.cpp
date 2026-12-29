#include "texts.hpp"
#include "crew/expedition.hpp"
#include "modules/base_module.hpp"
#include <format>

namespace space_station
{

    std::string Describe(Profession profession)
    {
        switch (profession)
        {
        case Profession::eEngineer:
            return "инженер";
        case Profession::eDoctor:
            return "врач";
        case Profession::ePilot:
            return "пилот";
        case Profession::eGuard:
            return "охранник";
        case Profession::eBotanist:
            return "ботаник";
        }
        return "?";
    }

    std::string Describe(Status status)
    {
        switch (status)
        {
        case Status::eHealthy:
            return "Здоров";
        case Status::eWounded:
            return "Ранен";
        case Status::eDead:
            return "Погиб";
        }
        return "?";
    }

    std::string Describe(Outcome outcome)
    {
        switch (outcome)
        {
        case Outcome::eEvacuated:
            return "эвакуация";
        case Outcome::eCrewDead:
            return "экипаж погиб";
        case Outcome::eStationLost:
            return "станция разрушена";
        case Outcome::eInProgress:
            break;
        }
        return "не окончена";
    }

    std::string Describe(const Assignment& assignment)
    {
        return std::visit(
            Overloaded{
                [](const Rest&) -> std::string { return "отдых"; },
                [](const Treatment&) -> std::string { return "лечение в медотсеке"; },
                [](const WorkIn& work) { return "работа: " + work.module->GetName(); },
                [](const RepairOf& repair) { return "ремонт: " + repair.module->GetName(); },
                [](const GoOutside& expedition) { return "экспедиция: " + expedition.zone->name; },
            },
            assignment);
    }

    std::string DescribeInDetail(const Assignment& assignment)
    {
        return std::visit(
            Overloaded{
                [](const Rest&) -> std::string { return "Отдых (восстановить немного здоровья)"; },
                [](const Treatment&) -> std::string { return "Лечение в медотсеке (1 медикамент)"; },
                [](const WorkIn& work) {
                    return std::format("Работа: {} ({})", work.module->GetName(), work.module->GetPurpose());
                },
                [](const RepairOf& repair) {
                    return std::format("Ремонт: {}, сейчас {}% ({} детали)", repair.module->GetName(),
                        repair.module->GetDurability(), BaseModule::REPAIR_COST);
                },
                [](const GoOutside& expedition) {
                    return std::format("Экспедиция: {} ({}; риск ранения {}%)", expedition.zone->name,
                        expedition.zone->description, expedition.zone->risk);
                },
            },
            assignment);
    }

    Color GetColor(EntryKind kind)
    {
        switch (kind)
        {
        case EntryKind::eGood:
            return Color::eGreen;
        case EntryKind::eWarning:
            return Color::eYellow;
        case EntryKind::eDanger:
            return Color::eRed;
        case EntryKind::eInfo:
            break;
        }
        return Color::eGray;
    }

    Color GetColor(Status status)
    {
        switch (status)
        {
        case Status::eHealthy:
            return Color::eGreen;
        case Status::eWounded:
            return Color::eYellow;
        case Status::eDead:
            break;
        }
        return Color::eRed;
    }

} // namespace space_station
