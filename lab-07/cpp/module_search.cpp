#include "module_search.hpp"
#include <algorithm>
#include <string>

namespace space_station
{

    const BaseModule* FindModule(const ModuleList& modules, std::string_view name)
    {
        const auto found = std::ranges::find_if(modules, [name](const auto& module) {
            return module->GetName() == name;
        });
        return found != modules.end() ? found->get() : nullptr; // не найден — обычный результат поиска, а не ошибка
    }

    const BaseModule* FindModule(const ModuleList& modules, int serialNumber)
    {
        std::string serial = std::to_string(serialNumber);
        while (serial.size() < 3)
        {
            serial = "0" + serial;
        }
        serial = "MOD-" + serial;

        const auto found = std::ranges::find_if(modules, [&serial](const auto& module) {
            return module->GetSerial() == serial;
        });
        return found != modules.end() ? found->get() : nullptr;
    }

} // namespace space_station
