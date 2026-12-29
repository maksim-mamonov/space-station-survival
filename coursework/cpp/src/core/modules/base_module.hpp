#pragma once

#include "crew/survivor.hpp"
#include "supplies.hpp"
#include <compare>
#include <string>
#include <vector>

namespace space_station
{

    using Workers = std::vector<const Survivor*>;

    // Отсек станции — абстрактный базовый класс. Общее для всех: номер, имя, прочность, ремонт
    // и правило «разрушенный не работает». Чем отсек полезен, определяет наследник.
    class BaseModule
    {
    private:
        std::string m_serial{};
        std::string m_name{};
        int m_durability{ MAX_DURABILITY };
        bool m_isDestroyed{ false }; // снимается только при полном восстановлении

    public:
        static constexpr int MAX_DURABILITY = 100;
        static constexpr int REPAIR_COST = 3;
        static constexpr int REPAIR_AMOUNT = 25;
        static constexpr int ENGINEER_REPAIR_BONUS = 15;

        virtual ~BaseModule() = default;

        // Отсек существует в одном экземпляре, и на него указывают задания экипажа
        BaseModule(const BaseModule&) = delete;
        BaseModule& operator=(const BaseModule&) = delete;

        // Энергии в сутки, пока отсек работает
        [[nodiscard]] virtual int GetEnergyUsage() const = 0;

        // Коротко: что отсек даёт станции
        [[nodiscard]] virtual std::string GetPurpose() const = 0;

        // Есть ли смысл назначать сюда людей
        [[nodiscard]] virtual bool AcceptsWorkers() const
        {
            return false;
        }

        // Потребляет ли отсек энергию и производит ли что-нибудь в эти сутки
        [[nodiscard]] virtual bool IsRunning() const
        {
            return !m_isDestroyed;
        }

        // Сколько отсек даст за сутки с такими работниками. Разрушенный или выключенный — ничего.
        // Невиртуальный метод вызывает закрытый виртуальный Produce: правило записано один раз.
        [[nodiscard]] Supplies DailyOutput(const Workers& workers) const
        {
            return IsRunning() ? Produce(workers) : Supplies{};
        }

        void TakeDamage(int amount);

        // Ремонт за REPAIR_COST деталей. Инженер восстанавливает больше.
        void Repair(const Survivor& worker);

        // Восстановление из сохранения; std::invalid_argument, если состояние недопустимо
        virtual void RestoreState(int durability, bool isDestroyed, bool isActive);

        // Очередь ремонта: сначала самые повреждённые, затем по номеру
        [[nodiscard]] std::strong_ordering operator<=>(const BaseModule& other) const;
        [[nodiscard]] bool operator==(const BaseModule& other) const;

        [[nodiscard]] const std::string& GetSerial() const
        {
            return m_serial;
        }

        [[nodiscard]] const std::string& GetName() const
        {
            return m_name;
        }

        [[nodiscard]] int GetDurability() const
        {
            return m_durability;
        }

        [[nodiscard]] bool IsDestroyed() const
        {
            return m_isDestroyed;
        }

    protected:
        BaseModule(std::string serial, std::string name);

        // Бросает ModuleDestroyed
        void EnsureOperational() const;

    private:
        [[nodiscard]] virtual Supplies Produce(const Workers& workers) const;
    };

} // namespace space_station
