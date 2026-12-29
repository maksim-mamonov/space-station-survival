#include "space_station.hpp"
#include "station_errors.hpp"
#include <algorithm>
#include <format>
#include <utility>

namespace space_station
{

    SpaceStation::SpaceStation(
        std::string name, ModuleList modules, std::vector<Survivor> crew, const Supplies& stock)
        : m_name{ std::move(name) }
        , m_modules{ std::move(modules) }
        , m_crew{ std::move(crew) }
        , m_stock{ stock }
    {
        // Без этих отсеков правила не работают: лучше узнать об этом сразу
        static_cast<void>(Find<LifeSupportModule>());
        static_cast<void>(Find<MedicalModule>());
        static_cast<void>(Find<DefenseModule>());
        static_cast<void>(Find<StorageModule>());
    }

    std::vector<Survivor*> SpaceStation::GetAlive()
    {
        std::vector<Survivor*> alive{};
        for (Survivor& survivor : m_crew)
        {
            if (survivor.IsAlive())
            {
                alive.push_back(&survivor);
            }
        }
        return alive;
    }

    int SpaceStation::CountAlive() const
    {
        return static_cast<int>(std::ranges::count_if(m_crew, &Survivor::IsAlive));
    }

    std::vector<BaseModule*> SpaceStation::GetIntactModules() const
    {
        std::vector<BaseModule*> intact{};
        for (const auto& module : m_modules)
        {
            if (!module->IsDestroyed())
            {
                intact.push_back(module.get());
            }
        }
        return intact;
    }

    std::vector<BaseModule*> SpaceStation::GetRepairQueue() const
    {
        std::vector<BaseModule*> queue{};
        std::ranges::transform(m_modules, std::back_inserter(queue), [](const auto& module) { return module.get(); });
        std::ranges::sort(queue, [](const BaseModule* left, const BaseModule* right) { return *left < *right; });
        return queue;
    }

    void SpaceStation::SetRationPolicy(std::unique_ptr<IRationPolicy> policy)
    {
        if (!policy)
        {
            throw std::invalid_argument{ "SetRationPolicy: правило пайка не задано" };
        }
        m_rationPolicy = std::move(policy);
    }

    void SpaceStation::Receive(const Supplies& supplies)
    {
        const int capacity = Find<StorageModule>().GetCapacity();
        m_stock = (m_stock + supplies).LimitedTo({ capacity, capacity, capacity, capacity, capacity });
    }

    Supplies SpaceStation::TakeUpTo(const Supplies& wanted)
    {
        const Supplies taken = m_stock.LimitedTo(wanted);
        m_stock -= taken;
        return taken;
    }

    bool SpaceStation::HasSkilled(Profession profession) const
    {
        return std::ranges::any_of(m_crew, [=](const Survivor& survivor) { return survivor.HasSkill(profession); });
    }

    Workers SpaceStation::WorkersOf(const BaseModule& module) const
    {
        Workers workers{};
        for (const Survivor& survivor : m_crew)
        {
            const auto* const work = std::get_if<WorkIn>(&survivor.GetAssignment());
            if (survivor.IsAlive() && work != nullptr && work->module == &module)
            {
                workers.push_back(&survivor);
            }
        }
        return workers;
    }

    std::optional<std::string> SpaceStation::WhyCannotAssign(
        const Survivor& survivor, const Assignment& assignment) const
    {
        if (!survivor.IsAlive())
        {
            return "выживший погиб";
        }

        // Ресурсы, уже обещанные другим: свой прежний заказ при замене задания не считается
        Supplies needed = CostOf(assignment);
        for (const Survivor& other : m_crew)
        {
            if (&other != &survivor)
            {
                needed += CostOf(other.GetAssignment());
            }
        }

        using Reason = std::optional<std::string>;
        return std::visit(
            Overloaded{
                [](const Rest&) -> Reason { return std::nullopt; },
                [](const WorkIn& work) -> Reason {
                    if (!work.module->AcceptsWorkers())
                    {
                        return "здесь работать не нужно";
                    }
                    if (work.module->IsDestroyed())
                    {
                        return "отсек разрушен";
                    }
                    return std::nullopt;
                },
                [&](const RepairOf& repair) -> Reason {
                    if (!survivor.IsHealthy())
                    {
                        return "раненый не может ремонтировать";
                    }
                    if (repair.module->GetDurability() == BaseModule::MAX_DURABILITY)
                    {
                        return "отсек цел";
                    }
                    if (!m_stock.Covers(needed))
                    {
                        return std::format("нужно {} детали", BaseModule::REPAIR_COST);
                    }
                    return std::nullopt;
                },
                [&](const Treatment&) -> Reason {
                    if (survivor.IsHealthy())
                    {
                        return "лечение не требуется";
                    }
                    if (Find<MedicalModule>().IsDestroyed())
                    {
                        return "медотсек разрушен";
                    }
                    if (!m_stock.Covers(needed))
                    {
                        return "нет медикаментов";
                    }
                    return std::nullopt;
                },
                [&](const GoOutside&) -> Reason {
                    if (!survivor.IsHealthy())
                    {
                        return "раненых в экспедицию не отправляют";
                    }
                    return std::nullopt;
                },
            },
            assignment);
    }

    void SpaceStation::Assign(Survivor& survivor, const Assignment& assignment)
    {
        if (const auto reason = WhyCannotAssign(survivor, assignment))
        {
            throw StationError{ survivor.GetName() + ": " + *reason };
        }
        survivor.m_assignment = assignment;
    }

    void SpaceStation::ResetDailyAssignments()
    {
        for (Survivor& survivor : m_crew)
        {
            const auto* const work = std::get_if<WorkIn>(&survivor.m_assignment);
            if (work == nullptr || work->module->IsDestroyed())
            {
                survivor.m_assignment = Rest{};
            }
        }
    }

    Supplies SpaceStation::CostOf(const Assignment& assignment)
    {
        if (std::holds_alternative<RepairOf>(assignment))
        {
            return { .parts = BaseModule::REPAIR_COST };
        }
        if (std::holds_alternative<Treatment>(assignment))
        {
            return MedicalModule::TREATMENT_COST;
        }
        return {};
    }

} // namespace space_station
