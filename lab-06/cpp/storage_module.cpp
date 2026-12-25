#include "storage_module.hpp"
#include "station_errors.hpp"
#include <iostream>
#include <stdexcept>
#include <utility>

namespace space_station
{

    StorageModule::StorageModule(std::string_view name, std::shared_ptr<PowerCircuit> circuit, int capacity, int parts)
        : BaseModule{ name, std::move(circuit) }
        , m_parts{ parts }
        , m_capacity{ capacity }
    {
        // Нарушение при создании — ошибка программиста, а не игровая ситуация: std::logic_error
        if (capacity <= 0 || parts < 0 || parts > capacity)
        {
            throw std::invalid_argument{ "StorageModule: неверная вместимость или число деталей" };
        }
        std::cout << "[StorageModule] Конструктор с параметрами: " << GetName() << ", деталей " << m_parts
            << " из " << m_capacity << "\n";
    }

    StorageModule::~StorageModule() noexcept
    {
        std::cout << "[StorageModule] ~StorageModule: "
            << (GetName().empty() ? "пустой объект" : GetName()) << "\n";
    }

    std::unique_ptr<BaseModule> StorageModule::Clone() const
    {
        return std::make_unique<StorageModule>(*this);
    }

    std::string StorageModule::Describe() const
    {
        return BaseModule::Describe() + ", деталей " + std::to_string(m_parts) + " из " + std::to_string(m_capacity);
    }

    int StorageModule::TakeParts(int count)
    {
        EnsureOperational("Выдача деталей");
        if (count > m_parts)
        {
            throw NotEnoughResource{ "детали", static_cast<double>(count), static_cast<double>(m_parts) };
        }

        m_parts -= count;
        std::cout << "[StorageModule] Со склада \"" << GetName() << "\" выдано деталей: " << count
            << ", осталось " << m_parts << "\n";
        return count;
    }

} // namespace space_station
