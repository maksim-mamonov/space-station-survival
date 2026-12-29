#pragma once

#include "crew/ration_policy.hpp"
#include "crew/survivor.hpp"
#include "modules/base_module.hpp"
#include "modules/production_modules.hpp"
#include "modules/service_modules.hpp"
#include "supplies.hpp"
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace space_station
{

    using ModuleList = std::vector<std::unique_ptr<BaseModule>>;

    // Космическая станция: отсеки (композиция), экипаж и общий реестр припасов.
    // Следит за правилами, которые касаются нескольких объектов сразу.
    class SpaceStation
    {
    private:
        std::string m_name{};
        ModuleList m_modules{};
        std::vector<Survivor> m_crew{}; // состав не меняется, поэтому ссылки на выживших надёжны
        Supplies m_stock{};
        std::unique_ptr<IRationPolicy> m_rationPolicy{ std::make_unique<NormalRation>() };
        bool m_isEvacuated{ false };

    public:
        // std::invalid_argument, если нет одного из обязательных отсеков
        SpaceStation(std::string name, ModuleList modules, std::vector<Survivor> crew, const Supplies& stock);

        [[nodiscard]] const std::string& GetName() const
        {
            return m_name;
        }

        [[nodiscard]] const ModuleList& GetModules() const
        {
            return m_modules;
        }

        [[nodiscard]] std::vector<Survivor>& GetCrew()
        {
            return m_crew;
        }

        [[nodiscard]] const std::vector<Survivor>& GetCrew() const
        {
            return m_crew;
        }

        // Первый отсек нужного вида: station.Find<ReactorModule>()
        template <typename Module>
        [[nodiscard]] Module& Find() const
        {
            for (const auto& module : m_modules)
            {
                if (auto* const found = dynamic_cast<Module*>(module.get()))
                {
                    return *found;
                }
            }
            throw std::invalid_argument{ "SpaceStation: на станции нет нужного отсека" };
        }

        [[nodiscard]] std::vector<Survivor*> GetAlive();
        [[nodiscard]] int CountAlive() const;
        [[nodiscard]] std::vector<BaseModule*> GetIntactModules() const;

        // Все отсеки, самые повреждённые первыми
        [[nodiscard]] std::vector<BaseModule*> GetRepairQueue() const;

        [[nodiscard]] const Supplies& GetStock() const
        {
            return m_stock;
        }

        [[nodiscard]] bool IsEvacuated() const
        {
            return m_isEvacuated;
        }

        [[nodiscard]] bool IsLost() const
        {
            return GetIntactModules().empty();
        }

        [[nodiscard]] const IRationPolicy& GetRationPolicy() const
        {
            return *m_rationPolicy;
        }

        void SetRationPolicy(std::unique_ptr<IRationPolicy> policy);

        [[nodiscard]] Supplies GetDailyUsage() const
        {
            return m_rationPolicy->PerPerson() * CountAlive();
        }

        // Лишнее не помещается на склад и пропадает
        void Receive(const Supplies& supplies);

        // Нехватка — NotEnoughResource, запас при этом не меняется
        void Spend(const Supplies& supplies)
        {
            m_stock -= supplies;
        }

        // Забрать сколько есть, но не больше требуемого; возвращает, сколько удалось забрать
        Supplies TakeUpTo(const Supplies& wanted);

        [[nodiscard]] bool HasSkilled(Profession profession) const;
        [[nodiscard]] Workers WorkersOf(const BaseModule& module) const;

        // Почему задание выдать нельзя; std::nullopt — можно
        [[nodiscard]] std::optional<std::string> WhyCannotAssign(
            const Survivor& survivor, const Assignment& assignment) const;

        // StationError с причиной, если нельзя
        void Assign(Survivor& survivor, const Assignment& assignment);

        // Постоянная работа сохраняется, разовые задания сбрасываются
        void ResetDailyAssignments();

        void Evacuate()
        {
            m_isEvacuated = true;
        }

        // Сколько припасов потребует задание в конце суток
        [[nodiscard]] static Supplies CostOf(const Assignment& assignment);
    };

} // namespace space_station
