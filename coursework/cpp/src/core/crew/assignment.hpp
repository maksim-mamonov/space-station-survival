#pragma once

#include <variant>

namespace space_station
{

    class BaseModule;
    struct Zone;

    // Задание на сутки: ровно один из пяти вариантов, у каждого свои данные.
    // Указатели не владеют: отсеки принадлежат станции, зоны — статический массив.
    struct Rest
    {
    };

    struct WorkIn
    {
        BaseModule* module{ nullptr };
    };

    struct RepairOf
    {
        BaseModule* module{ nullptr };
    };

    struct Treatment
    {
    };

    struct GoOutside
    {
        const Zone* zone{ nullptr };
    };

    using Assignment = std::variant<Rest, WorkIn, RepairOf, Treatment, GoOutside>;

    // Набор лямбд как один функциональный объект для std::visit (из ЛР 7).
    // Если обработку варианта забыть, программа не скомпилируется.
    template <typename... Handlers>
    struct Overloaded : Handlers...
    {
        using Handlers::operator()...;
    };

    template <typename... Handlers>
    Overloaded(Handlers...) -> Overloaded<Handlers...>;

} // namespace space_station
