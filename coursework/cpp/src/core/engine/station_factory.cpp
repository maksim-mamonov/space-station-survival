#include "engine/station_factory.hpp"
#include <format>

namespace space_station
{

    namespace
    {

        // Номера идут по порядку перечисления типов: MOD-001, MOD-002...
        template <typename... Modules>
        ModuleList MakeModules()
        {
            ModuleList modules{};
            (modules.push_back(std::make_unique<Modules>(std::format("MOD-{:03}", modules.size() + 1))), ...);
            return modules;
        }

    } // namespace

    SpaceStation CreateStation(const Difficulty& difficulty)
    {
        SpaceStation station{ "Рассвет", CreateModules(), CreateCrew(), difficulty.startStock };

        // После аварии станция уже повреждена
        station.Find<LifeSupportModule>().TakeDamage(30);
        station.Find<DefenseModule>().TakeDamage(45);
        station.Find<StorageModule>().TakeDamage(20);
        return station;
    }

    ModuleList CreateModules()
    {
        // Реактор первым: он даёт энергию, которую в те же сутки потребляют остальные
        return MakeModules<ReactorModule, LifeSupportModule, GreenhouseModule, MedicalModule, DefenseModule,
            StorageModule>();
    }

    std::vector<Survivor> CreateCrew()
    {
        return {
            { "Орлова", Profession::eEngineer },
            { "Белова", Profession::eDoctor, 90 },
            { "Ветров", Profession::ePilot },
            { "Громов", Profession::eGuard, 120 },
            { "Лунина", Profession::eBotanist, 90 },
        };
    }

} // namespace space_station
