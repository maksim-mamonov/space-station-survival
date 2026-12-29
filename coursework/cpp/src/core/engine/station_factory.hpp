#pragma once

#include "engine/difficulty.hpp"
#include "space_station.hpp"

namespace space_station
{

    // Собирает станцию для новой партии
    [[nodiscard]] SpaceStation CreateStation(const Difficulty& difficulty);

    [[nodiscard]] ModuleList CreateModules();
    [[nodiscard]] std::vector<Survivor> CreateCrew();

} // namespace space_station
