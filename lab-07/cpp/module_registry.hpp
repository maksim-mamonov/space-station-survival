#pragma once

#include "base_module.hpp"
#include "module_search.hpp"
#include <cstddef>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace space_station
{

    // Реестр отсеков станции. Владеет объектами разных классов иерархии через
    // std::unique_ptr на абстрактный BaseModule: жилые отсеки, турели и склады лежат вместе.
    // std::vector: отсеки в основном обходят и сортируют, а добавляют в конец —
    // элементы подряд в памяти, доступ по номеру нужен и для std::sort.
    class ModuleRegistry
    {
    private:
        ModuleList m_modules{};
        int m_repairThreshold{ 60 }; // ниже этой прочности отсек пора ремонтировать

    public:
        void Add(std::unique_ptr<BaseModule> module);

        void SetRepairThreshold(int threshold)
        {
            m_repairThreshold = threshold;
        }

        // Самые повреждённые — в начале
        void SortByDurability();
        void SortByName();

        // Поиск; nullptr, если ничего не нашлось
        [[nodiscard]] const BaseModule* FindByPrefix(std::string_view prefix) const;
        [[nodiscard]] const BaseModule* MostDamaged() const;
        [[nodiscard]] const BaseModule* MostDurable() const;

        [[nodiscard]] bool HasDestroyed() const;

        // Лямбды внутри захватывают [this] и читают m_repairThreshold
        [[nodiscard]] std::size_t CountNeedingRepair() const;

        // Подборка без передачи владения: указатели действительны, пока реестр не изменился
        [[nodiscard]] std::vector<const BaseModule*> SelectNeedingRepair() const;

        [[nodiscard]] std::vector<std::string> GetNames() const;

        // Списать разрушенные отсеки; возвращает, сколько списано
        std::size_t RemoveDestroyed();

        [[nodiscard]] const ModuleList& GetModules() const
        {
            return m_modules;
        }

        [[nodiscard]] std::size_t Size() const
        {
            return m_modules.size();
        }
    };

} // namespace space_station
