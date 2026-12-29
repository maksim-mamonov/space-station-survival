#pragma once

#include "base_module.hpp"
#include <memory>
#include <string>
#include <string_view>

namespace space_station
{

    // Склад деталей — пассивный отсек. Он не реализует IActivatable:
    // включать его нечего, он просто хранит детали для ремонта.
    class StorageModule final : public BaseModule
    {
    private:
        int m_parts{ 0 };
        int m_capacity{ 0 };

    public:
        static constexpr int ENERGY_USAGE = 1; // освещение и климат

        StorageModule(std::string_view name, std::shared_ptr<PowerCircuit> circuit, int capacity, int parts);

        StorageModule(const StorageModule& other) = default;
        StorageModule(StorageModule&& other) noexcept = default;
        StorageModule& operator=(const StorageModule& other) = default;
        StorageModule& operator=(StorageModule&& other) noexcept = default;
        ~StorageModule() noexcept override;

        [[nodiscard]] int GetEnergyUsage() const override
        {
            return ENERGY_USAGE;
        }

        [[nodiscard]] std::unique_ptr<BaseModule> Clone() const override;
        [[nodiscard]] std::string Describe() const override;

        // Выдать детали со склада. NotEnoughResource, если столько нет.
        int TakeParts(int count);

        [[nodiscard]] int GetParts() const
        {
            return m_parts;
        }
    };

} // namespace space_station
