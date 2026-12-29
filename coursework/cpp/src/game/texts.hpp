#pragma once

#include "crew/assignment.hpp"
#include "crew/survivor.hpp"
#include "engine/game_session.hpp"
#include "journal.hpp"
#include "terminal.hpp"
#include <string>

namespace space_station
{

    // Русские названия для перечислений и заданий
    [[nodiscard]] std::string Describe(Profession profession);
    [[nodiscard]] std::string Describe(Status status);
    [[nodiscard]] std::string Describe(Outcome outcome);
    [[nodiscard]] std::string Describe(const Assignment& assignment);

    // То же, но с подробностями для меню выбора
    [[nodiscard]] std::string DescribeInDetail(const Assignment& assignment);

    [[nodiscard]] Color GetColor(EntryKind kind);
    [[nodiscard]] Color GetColor(Status status);

    // Имена через запятую
    template <typename Survivors>
    [[nodiscard]] std::string JoinNames(const Survivors& survivors)
    {
        std::string names{};
        for (const Survivor* const survivor : survivors)
        {
            names += (names.empty() ? "" : ", ") + survivor->GetName();
        }
        return names;
    }

} // namespace space_station
