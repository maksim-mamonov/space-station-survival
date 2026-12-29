#pragma once

#include <string>

namespace space_station
{

    // Интерфейс объекта поведения: правило суточного пайка экипажа.
    // Станция не решает сама, сколько выдавать, а поручает это правилу.
    class IRationPolicy
    {
    public:
        virtual ~IRationPolicy() = default;

        [[nodiscard]] virtual double OxygenPerDay(int crew) const = 0; // процентов баллона
        [[nodiscard]] virtual int FoodPerDay(int crew) const = 0;      // единиц провизии
        [[nodiscard]] virtual std::string GetName() const = 0;
    };

    // Обычный паёк: 2% кислорода и 2 единицы провизии на человека
    class NormalRation : public IRationPolicy
    {
    private:
        static constexpr double OXYGEN_PER_PERSON = 2.0;
        static constexpr int FOOD_PER_PERSON = 2;

    public:
        [[nodiscard]] double OxygenPerDay(int crew) const override
        {
            return crew * OXYGEN_PER_PERSON;
        }

        [[nodiscard]] int FoodPerDay(int crew) const override
        {
            return crew * FOOD_PER_PERSON;
        }

        [[nodiscard]] std::string GetName() const override
        {
            return "обычный паёк";
        }
    };

    // Экономия: 1% кислорода и 1 единица провизии на человека.
    // Меньше нельзя: суточный расход кислорода не меньше числа живых выживших.
    class EmergencyRation : public IRationPolicy
    {
    private:
        static constexpr double OXYGEN_PER_PERSON = 1.0;
        static constexpr int FOOD_PER_PERSON = 1;

    public:
        [[nodiscard]] double OxygenPerDay(int crew) const override
        {
            return crew * OXYGEN_PER_PERSON;
        }

        [[nodiscard]] int FoodPerDay(int crew) const override
        {
            return crew * FOOD_PER_PERSON;
        }

        [[nodiscard]] std::string GetName() const override
        {
            return "режим экономии";
        }
    };

} // namespace space_station
