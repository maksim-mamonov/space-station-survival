#include "module_registry.hpp"
#include <algorithm>
#include <iterator>
#include <utility>

namespace space_station
{

    void ModuleRegistry::Add(std::unique_ptr<BaseModule> module)
    {
        m_modules.push_back(std::move(module));
    }

    void ModuleRegistry::SortByDurability()
    {
        std::ranges::sort(m_modules, [](const auto& left, const auto& right) {
            return *left < *right; // operator<=> из ЛР 6: прочность, затем серийный номер
        });
    }

    void ModuleRegistry::SortByName()
    {
        std::ranges::sort(m_modules, [](const auto& left, const auto& right) {
            return left->GetName() < right->GetName();
        });
    }

    const BaseModule* ModuleRegistry::FindByPrefix(std::string_view prefix) const
    {
        const auto found = std::ranges::find_if(m_modules, [prefix](const auto& module) {
            return module->GetName().starts_with(prefix);
        });
        return found != m_modules.end() ? found->get() : nullptr;
    }

    const BaseModule* ModuleRegistry::MostDamaged() const
    {
        const auto found = std::ranges::min_element(m_modules, [](const auto& left, const auto& right) {
            return left->GetDurability() < right->GetDurability();
        });
        return found != m_modules.end() ? found->get() : nullptr;
    }

    const BaseModule* ModuleRegistry::MostDurable() const
    {
        const auto found = std::ranges::max_element(m_modules, [](const auto& left, const auto& right) {
            return left->GetDurability() < right->GetDurability();
        });
        return found != m_modules.end() ? found->get() : nullptr;
    }

    bool ModuleRegistry::HasDestroyed() const
    {
        return std::ranges::any_of(m_modules, [](const auto& module) { return module->IsDestroyed(); });
    }

    std::size_t ModuleRegistry::CountNeedingRepair() const
    {
        // [this]: лямбда читает поле объекта. Живёт она только внутри метода, объект её переживёт
        const auto count = std::ranges::count_if(m_modules, [this](const auto& module) {
            return module->GetDurability() < m_repairThreshold;
        });
        return static_cast<std::size_t>(count);
    }

    std::vector<const BaseModule*> ModuleRegistry::SelectNeedingRepair() const
    {
        // unique_ptr не копируется, поэтому в подборку идут обычные указатели
        std::vector<const BaseModule*> all{};
        std::ranges::transform(m_modules, std::back_inserter(all), [](const auto& module) { return module.get(); });

        std::vector<const BaseModule*> selected{};
        std::ranges::copy_if(all, std::back_inserter(selected), [this](const BaseModule* module) {
            return module->GetDurability() < m_repairThreshold;
        });
        return selected;
    }

    std::vector<std::string> ModuleRegistry::GetNames() const
    {
        std::vector<std::string> names{};
        std::ranges::transform(m_modules, std::back_inserter(names), [](const auto& module) {
            return module->GetName();
        });
        return names;
    }

    std::size_t ModuleRegistry::RemoveDestroyed()
    {
        // remove_if + erase одной функцией C++20; unique_ptr сам уничтожает отсек
        return std::erase_if(m_modules, [](const auto& module) { return module->IsDestroyed(); });
    }

} // namespace space_station
