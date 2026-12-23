#include "power_circuit.hpp"
#include "base_module.hpp"
#include <iostream>

namespace space_station
{

    PowerCircuit::PowerCircuit(std::string_view code, int maxLoad)
        : m_code{ code }
        , m_maxLoad{ maxLoad }
    {
    }

    void PowerCircuit::Rename(std::string_view code)
    {
        m_code = code;
    }

    void PowerCircuit::ReportModule(const BaseModule& module) const
    {
        // Describe() виртуальный: контур не знает, какой отсек ему передали,
        // но получит описание именно этого наследника
        std::cout << "[PowerCircuit " << m_code << "] Подключён отсек: " << module.Describe() << "\n";
    }

} // namespace space_station
