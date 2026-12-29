#pragma once

#include "supplies.hpp"
#include <functional>
#include <stdexcept>
#include <utility>

namespace space_station
{

    // Суточный расход экипажа. Правило пайка хранится не объектом поведения IRationPolicy (ЛР 5),
    // а в поле std::function: туда можно положить любую лямбду с подходящей сигнатурой.
    class RationCalculator
    {
    public:
        using Rule = std::function<Supplies(int)>; // принимает число живых, возвращает расход

    private:
        Rule m_rule{};

    public:
        explicit RationCalculator(Rule rule)
        {
            SetRule(std::move(rule));
        }

        void SetRule(Rule rule)
        {
            // Вызов пустого std::function бросил бы std::bad_function_call уже посреди игры
            if (!rule)
            {
                throw std::invalid_argument{ "RationCalculator: правило пайка не задано" };
            }
            m_rule = std::move(rule);
        }

        [[nodiscard]] Supplies DailyUsage(int crew) const
        {
            return m_rule(crew);
        }
    };

} // namespace space_station
