#pragma once

#include "i_activatable.hpp"
#include "station_errors.hpp"
#include <concepts>
#include <cstddef>
#include <iostream>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace space_station
{

    // Группа включаемых систем под одним управлением: «щиты», «жизнеобеспечение».
    // Группе всё равно, какие именно системы в ней, — важно, чтобы их можно было включать.
    // Это требование к параметру шаблона записано концептом std::derived_from.
    template <typename T>
        requires std::derived_from<T, IActivatable>
    class ModuleGroup
    {
    private:
        std::string m_name{};
        std::vector<std::unique_ptr<T>> m_items{};

    public:
        explicit ModuleGroup(std::string_view name)
            : m_name{ name }
        {
        }

        // ---- Обычные методы: всё, что им нужно, задано параметром класса T ----

        void Add(std::unique_ptr<T> item)
        {
            m_items.push_back(std::move(item));
        }

        [[nodiscard]] std::size_t Size() const
        {
            return m_items.size();
        }

        [[nodiscard]] const std::string& GetName() const
        {
            return m_name;
        }

        // Возвращает T&, а не IActivatable&: у элемента доступны все методы его класса без dynamic_cast
        [[nodiscard]] T& operator[](std::size_t index)
        {
            return *m_items.at(index); // at проверяет границы
        }

        [[nodiscard]] std::size_t CountActive() const
        {
            std::size_t count = 0;
            for (const auto& item : m_items)
            {
                if (item->IsActive()) // метод интерфейса IActivatable
                {
                    ++count;
                }
            }
            return count;
        }

        // Включить все системы группы, пока хватает энергии. Нехватка и разрушение —
        // ожидаемые ситуации: система пропускается, остальные включаются.
        std::size_t ActivateAll(int& stationEnergy)
        {
            std::cout << "[ModuleGroup " << m_name << "] Включение " << m_items.size() << " систем, энергии "
                << stationEnergy << "\n";
            std::size_t activated = 0;
            for (const auto& item : m_items)
            {
                try
                {
                    item->Activate(stationEnergy);
                    ++activated;
                }
                catch (const StationError& error)
                {
                    std::cout << "  [пропущено] " << item->GetSystemName() << ": " << error.what() << "\n";
                }
            }
            return activated;
        }

        std::vector<std::unique_ptr<T>> ReleaseAll()
        {
            return std::exchange(m_items, {}); // отдать всё, остаться пустым
        }

        // ---- Шаблонные методы: свой параметр шаблона помимо T ----

        // Забрать все системы из другой группы. U — любой наследник T:
        // в общую группу IActivatable можно перенести щиты, а в группу щитов — только щиты.
        template <typename U>
            requires std::derived_from<U, T>
        void TakeAll(ModuleGroup<U>& other)
        {
            for (auto& item : other.ReleaseAll())
            {
                m_items.push_back(std::move(item)); // unique_ptr<U> -> unique_ptr<T>
            }
        }

        // Сколько систем удовлетворяют условию. Pred — любой вызываемый объект от const T&.
        template <std::predicate<const T&> Pred>
        [[nodiscard]] std::size_t CountIf(Pred pred) const
        {
            std::size_t count = 0;
            for (const auto& item : m_items)
            {
                if (pred(*item))
                {
                    ++count;
                }
            }
            return count;
        }
    };

} // namespace space_station
