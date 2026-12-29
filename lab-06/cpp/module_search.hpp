#pragma once

#include "base_module.hpp"
#include <memory>
#include <string_view>
#include <vector>

namespace space_station
{

    using ModuleList = std::vector<std::unique_ptr<BaseModule>>;

    // Перегрузка: одно действие «найти отсек» — две версии с разными параметрами.
    // Компилятор выбирает версию по типу второго аргумента.

    // По имени отсека: FindModule(modules, "Склад")
    [[nodiscard]] const BaseModule* FindModule(const ModuleList& modules, std::string_view name);

    // По номеру из серийного номера MOD-NNN: FindModule(modules, 3) найдёт MOD-003
    [[nodiscard]] const BaseModule* FindModule(const ModuleList& modules, int serialNumber);

} // namespace space_station
