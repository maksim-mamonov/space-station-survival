#pragma once

#include "game_random.hpp"
#include "supplies.hpp"
#include <concepts>
#include <functional>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>

namespace space_station::tests
{

    // Небольшой запускатель проверок: внешние библиотеки для сборки проекта не нужны
    class TestRunner
    {
    private:
        int m_passed{ 0 };
        int m_failed{ 0 };

    public:
        void Run(const std::string& name, const std::function<void()>& test)
        {
            try
            {
                test();
                ++m_passed;
                std::cout << "  [ок]     " << name << std::endl;
            }
            catch (const std::exception& error)
            {
                ++m_failed;
                std::cout << "  [ОШИБКА] " << name << ": " << error.what() << std::endl;
            }
        }

        void PrintSummary() const
        {
            std::cout << "\nПройдено: " << m_passed << ", ошибок: " << m_failed << "\n";
        }

        [[nodiscard]] bool AllPassed() const
        {
            return m_failed == 0;
        }
    };

    // Значение для сообщения об ошибке: припасы, перечисления, числа и строки
    template <typename T>
    std::string ToText(const T& value)
    {
        if constexpr (std::same_as<T, Supplies>)
        {
            return value.ToString();
        }
        else if constexpr (std::is_enum_v<T>)
        {
            return std::to_string(static_cast<int>(value));
        }
        else
        {
            std::ostringstream text{};
            text << value;
            return text.str();
        }
    }

    template <typename T>
    void CheckEqual(const T& expected, const T& actual, const std::string& what)
    {
        if (!(expected == actual))
        {
            throw std::runtime_error{ what + ": ожидалось " + ToText(expected) + ", получено " + ToText(actual) };
        }
    }

    inline void CheckTrue(bool condition, const std::string& what)
    {
        CheckEqual(true, condition, what);
    }

    template <typename Exception, std::invocable Action>
    void CheckThrows(Action action, const std::string& what)
    {
        try
        {
            action();
        }
        catch (const Exception&)
        {
            return;
        }
        throw std::runtime_error{ what + ": ожидалось исключение" };
    }

    // Вместо случайности — один и тот же ответ: минимум или максимум диапазона
    class FixedRandom final : public IRandomSource
    {
    private:
        bool m_alwaysMax{ false };

    public:
        explicit FixedRandom(bool alwaysMax)
            : m_alwaysMax{ alwaysMax }
        {
        }

        [[nodiscard]] int Next(int min, int max) override
        {
            return m_alwaysMax ? max : min;
        }
    };

} // namespace space_station::tests
