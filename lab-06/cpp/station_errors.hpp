#pragma once

#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace space_station
{

    // Общий класс ошибок предметной области: нарушение правил станции.
    // Наследник std::runtime_error — значит, catch (const std::exception&) его тоже перехватит.
    class StationError : public std::runtime_error
    {
    public:
        explicit StationError(const std::string& message)
            : std::runtime_error{ message }
        {
        }
    };

    // Правило: отсек в состоянии «Разрушен» не работает до восстановления
    class ModuleDestroyed : public StationError
    {
    public:
        ModuleDestroyed(std::string_view moduleName, std::string_view action)
            : StationError{ std::string{ action } + " невозможен(-на): отсек «" + std::string{ moduleName }
                + "» разрушен и не работает до ремонта" }
        {
        }
    };

    // Правило: действие требует ресурса, а на станции его меньше, чем нужно
    // (энергия для щита, детали для ремонта, кислород в баллоне, провизия для пайка)
    class NotEnoughResource : public StationError
    {
    private:
        std::string m_resource{};
        double m_required{ 0.0 };
        double m_available{ 0.0 };

    public:
        NotEnoughResource(std::string_view resource, double required, double available)
            : StationError{ "не хватает ресурса «" + std::string{ resource } + "»: нужно " + Format(required)
                + ", в наличии " + Format(available) }
            , m_resource{ resource }
            , m_required{ required }
            , m_available{ available }
        {
        }

        [[nodiscard]] const std::string& GetResource() const
        {
            return m_resource;
        }

        [[nodiscard]] double GetShortage() const
        {
            return m_required - m_available;
        }

    private:
        // Число без лишних нулей: 5, а не 5.000000 (поток, в отличие от std::to_string, не зависит от setlocale)
        [[nodiscard]] static std::string Format(double value)
        {
            std::ostringstream text{};
            text << value;
            return text.str();
        }
    };

} // namespace space_station
