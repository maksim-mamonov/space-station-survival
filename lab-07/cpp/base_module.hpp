#pragma once

#include "power_circuit.hpp"
#include <compare>
#include <memory>
#include <ostream>
#include <string>
#include <string_view>

namespace space_station
{

    // Отсек станции — абстрактный базовый класс.
    // Общее для всех отсеков: серийный номер, имя, прочность и энергоконтур.
    // У каждого вида отсека своё энергопотребление (чисто виртуальный метод).
    class BaseModule
    {
    private:
        // Статическое поле: одно на все отсеки, последний выданный серийный номер
        inline static int m_lastSerial{ 0 };

        std::string m_serial{};
        std::string m_name{};
        int m_durability{ MAX_DURABILITY };
        std::shared_ptr<PowerCircuit> m_circuit{};

        static std::string NextSerial();

    public:
        static constexpr int MAX_DURABILITY = 100; // прочность в процентах
        static constexpr int REPAIR_COST = 3;      // деталей на один ремонт
        static constexpr int REPAIR_AMOUNT = 25;   // сколько прочности восстанавливает ремонт

        // Виртуальный деструктор: наследник уничтожается через указатель на BaseModule.
        // noexcept: деструктор не бросает исключений, иначе свёртка стека аварийно завершит программу
        virtual ~BaseModule() noexcept;

        // Чисто виртуальные методы: делают класс абстрактным
        [[nodiscard]] virtual int GetEnergyUsage() const = 0;
        [[nodiscard]] virtual std::unique_ptr<BaseModule> Clone() const = 0;

        // Есть реализация, наследник может дополнить или заменить её
        [[nodiscard]] virtual std::string Describe() const;

        // Невиртуальный метод: выбирается при компиляции по типу указателя или ссылки (раннее связывание)
        [[nodiscard]] std::string GetKind() const
        {
            return "отсек станции";
        }

        // Сравнение отсеков. Порядок — очередь ремонта: сначала менее прочные,
        // при равной прочности — по серийному номеру. == сравнивает те же поля,
        // поэтому равные по == отсеки никогда не окажутся «меньше» или «больше» по <=>.
        [[nodiscard]] bool operator==(const BaseModule& other) const;
        [[nodiscard]] std::strong_ordering operator<=>(const BaseModule& other) const;

        // Содержательные методы
        void TakeDamage(int amount); // std::invalid_argument при отрицательном уроне
        int Repair(int availableParts); // возвращает, сколько деталей потрачено; NotEnoughResource, если деталей мало
        void RenameCircuit(std::string_view code);
        void ReportToCircuit() const;

        // Статический метод: работает без объекта
        [[nodiscard]] static int GetIssuedCount()
        {
            return m_lastSerial;
        }

        // Геттеры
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
            return m_durability == 0;
        }

    protected:
        // Конструкторы protected: создать BaseModule может только наследник
        BaseModule();
        BaseModule(std::string_view name, std::shared_ptr<PowerCircuit> circuit);

        // Копирование и перемещение protected: так нельзя «срезать» наследника,
        // скопировав его в переменную типа BaseModule. Полная копия — через Clone().
        // Правило пяти: копирование глубокое, поэтому все пять операций написаны.
        BaseModule(const BaseModule& other);
        BaseModule(BaseModule&& other) noexcept;
        BaseModule& operator=(const BaseModule& other);
        BaseModule& operator=(BaseModule&& other) noexcept;

        // Общая часть описания, из которой наследники собирают своё
        [[nodiscard]] std::string Header() const;

        // Проверка правила «разрушенный отсек не работает».
        // Нужна наследникам перед выполнением своей функции; бросает ModuleDestroyed.
        void EnsureOperational(std::string_view action) const;
    };

    // Вывод любого отсека через ссылку на абстрактный класс.
    // Оператор не может быть виртуальным, поэтому поручает работу виртуальному Describe():
    // печатается описание настоящего типа объекта. friend не нужен — Describe() открытый.
    std::ostream& operator<<(std::ostream& out, const BaseModule& module);

} // namespace space_station
