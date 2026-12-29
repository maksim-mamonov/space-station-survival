#pragma once

#include <string>
#include <string_view>

namespace space_station
{

    class BaseModule; // объявление: контуру нужна только ссылка на отсек

    // Энергоконтур — линия питания, к которой подключён отсек.
    // Правило нуля: поля (std::string, int) сами умеют копироваться и
    // освобождаться, поэтому ни одна из пяти специальных операций не написана.
    class PowerCircuit
    {
    private:
        std::string m_code{};
        int m_maxLoad{ 0 };

    public:
        PowerCircuit(std::string_view code, int maxLoad);

        void Rename(std::string_view code);

        // Отсек передаёт сюда сам себя (*this), контур печатает, кто к нему подключён
        void ReportModule(const BaseModule& module) const;

        [[nodiscard]] const std::string& GetCode() const
        {
            return m_code;
        }

        [[nodiscard]] int GetMaxLoad() const
        {
            return m_maxLoad;
        }
    };

} // namespace space_station
