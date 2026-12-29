#pragma once

#include <format>
#include <stdexcept>
#include <string>
#include <string_view>

namespace space_station
{

    // Нарушение правил игры. Интерфейс показывает сообщение игроку, игра продолжается.
    // Ошибки программиста (отрицательный урон и т. п.) — это std::invalid_argument.
    class StationError : public std::runtime_error
    {
    public:
        explicit StationError(const std::string& message)
            : std::runtime_error{ message }
        {
        }
    };

    // Правило: отсек в состоянии «Разрушен» не работает до полного восстановления
    class ModuleDestroyed : public StationError
    {
    public:
        explicit ModuleDestroyed(std::string_view moduleName)
            : StationError{ std::format("отсек «{}» разрушен и не работает до полного восстановления", moduleName) }
        {
        }
    };

    // Правило: действие требует ресурса, а на станции его меньше, чем нужно
    class NotEnoughResource : public StationError
    {
    public:
        NotEnoughResource(std::string_view resource, int required, int available)
            : StationError{ std::format("не хватает ресурса «{}»: нужно {}, в наличии {}", resource, required, available) }
        {
        }
    };

} // namespace space_station
