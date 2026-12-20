#include "module_search.hpp"
#include <string>

namespace space_station
{

    const BaseModule* FindModule(const ModuleList& modules, std::string_view name)
    {
        for (const auto& module : modules)
        {
            if (module->GetName() == name)
            {
                return module.get();
            }
        }
        return nullptr; // не найден — обычный результат поиска, а не ошибка
    }

    const BaseModule* FindModule(const ModuleList& modules, int serialNumber)
    {
        std::string serial = std::to_string(serialNumber);
        while (serial.size() < 3)
        {
            serial = "0" + serial;
        }
        serial = "MOD-" + serial;

        for (const auto& module : modules)
        {
            if (module->GetSerial() == serial)
            {
                return module.get();
            }
        }
        return nullptr;
    }

} // namespace space_station
