#pragma once

#include "life_support_module.hpp"
#include "ration_policy.hpp"
#include <memory>
#include <string>
#include <string_view>

namespace space_station
{

    class SpaceStation
    {
    private:
        std::string m_stationName;

        // Композиция: модуль жизнеобеспечения — поле по значению.
        // Он создаётся и уничтожается вместе со станцией, указатель не нужен.
        LifeSupportModule m_lifeSupport;

        int m_crew{ 0 };
        int m_food{ 0 };
        int m_day{ 0 };

        // Объект поведения: станция владеет правилом пайка и поручает ему расчёт расхода
        std::unique_ptr<IRationPolicy> m_rationPolicy{};

        static constexpr auto TAG = "space_station";

    public:
        // Статическое конфигурирование: правило пайка задаётся при создании станции
        SpaceStation(std::string_view stationName, std::string_view moduleName, int crew, int food,
            std::unique_ptr<IRationPolicy> rationPolicy);
        ~SpaceStation() noexcept;

        // Подключение внешнего баллона к встроенному модулю.
        // Часть наружу не отдаётся: станция сама делегирует вызов своему модулю.
        void ConnectOxygenTank(const std::shared_ptr<OxygenTank>& tank);

        // Динамическое конфигурирование: правило меняется во время игры
        void SetRationPolicy(std::unique_ptr<IRationPolicy> rationPolicy);

        // Содержательные методы
        void ActivateStation();
        void RunDay(); // суточный расход по текущему правилу; NotEnoughResource, если запасов мало

        // Геттеры
        [[nodiscard]] std::string_view GetStationName() const
        {
            return m_stationName;
        }

        [[nodiscard]] int GetFood() const
        {
            return m_food;
        }
    };

} // namespace space_station
