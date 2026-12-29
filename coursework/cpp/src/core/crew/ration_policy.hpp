#pragma once

#include "supplies.hpp"
#include <string_view>

namespace space_station
{

    // Объект поведения: правило суточного пайка (шаблон «Стратегия»).
    // Станция не решает сама, сколько выдавать, а поручает это правилу.
    class IRationPolicy
    {
    public:
        virtual ~IRationPolicy() = default;

        [[nodiscard]] virtual std::string_view GetName() const = 0;

        // Расход на одного живого выжившего. Кислорода не меньше 1.
        [[nodiscard]] virtual Supplies PerPerson() const = 0;

        // Сколько здоровья теряет каждый из-за скудного пайка
        [[nodiscard]] virtual int GetHealthPenalty() const = 0;
    };

    class NormalRation final : public IRationPolicy
    {
    public:
        [[nodiscard]] std::string_view GetName() const override
        {
            return "обычный паёк";
        }

        [[nodiscard]] Supplies PerPerson() const override
        {
            return { .oxygen = 2, .food = 2 };
        }

        [[nodiscard]] int GetHealthPenalty() const override
        {
            return 0;
        }
    };

    class EmergencyRation final : public IRationPolicy
    {
    public:
        [[nodiscard]] std::string_view GetName() const override
        {
            return "режим экономии";
        }

        [[nodiscard]] Supplies PerPerson() const override
        {
            return { .oxygen = 1, .food = 1 };
        }

        [[nodiscard]] int GetHealthPenalty() const override
        {
            return 6;
        }
    };

} // namespace space_station
