#include "base_module.hpp"
#include "station_errors.hpp"
#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <utility>

namespace space_station
{

    std::string BaseModule::NextSerial()
    {
        ++m_lastSerial;

        // Конкатенация строк: «MOD-» + номер, дополненный нулями до трёх цифр
        std::string number = std::to_string(m_lastSerial);
        while (number.size() < 3)
        {
            number = "0" + number;
        }
        return "MOD-" + number;
    }

    BaseModule::BaseModule()
        : m_serial{ NextSerial() }
        , m_name{ "Безымянный отсек" }
        , m_circuit{ std::make_shared<PowerCircuit>("РЕЗЕРВ", 10) }
    {
        std::cout << "[BaseModule] Конструктор по умолчанию: " << m_name << " (" << m_serial << ")\n";
    }

    BaseModule::BaseModule(std::string_view name, std::shared_ptr<PowerCircuit> circuit)
        : m_serial{ NextSerial() }
        , m_name{ name }
        , m_circuit{ std::move(circuit) }
    {
        std::cout << "[BaseModule] Конструктор с параметрами: " << m_name << " (" << m_serial << ")\n";
    }

    BaseModule::BaseModule(const BaseModule& other)
        : m_serial{ NextSerial() } // копия — новый блок, у него свой серийный номер
        , m_name{ other.m_name }
        , m_durability{ other.m_durability }
        // Глубокая копия: у копии собственный энергоконтур — копия чужого
        , m_circuit{ other.m_circuit ? std::make_shared<PowerCircuit>(*other.m_circuit) : nullptr }
    {
        std::cout << "[BaseModule] Конструктор копирования: " << m_name << " (" << other.m_serial
            << " -> " << m_serial << "), энергоконтур скопирован\n";
    }

    BaseModule::BaseModule(BaseModule&& other) noexcept
        : m_serial{ std::exchange(other.m_serial, {}) } // тот же блок, номер переходит к новому владельцу
        , m_name{ std::exchange(other.m_name, {}) }
        , m_durability{ other.m_durability }
        , m_circuit{ std::move(other.m_circuit) }
    {
        std::cout << "[BaseModule] Конструктор перемещения: " << m_name << " (" << m_serial << ")\n";
    }

    BaseModule& BaseModule::operator=(const BaseModule& other)
    {
        // this: проверка самоприсваивания, иначе объект копировал бы сам себя
        if (this == &other)
        {
            std::cout << "[BaseModule] Самоприсваивание " << m_serial << " пропущено\n";
            return *this;
        }

        // Серийный номер не копируется: это по-прежнему тот же блок
        m_name = other.m_name;
        m_durability = other.m_durability;
        m_circuit = other.m_circuit ? std::make_shared<PowerCircuit>(*other.m_circuit) : nullptr;
        std::cout << "[BaseModule] Копирующее присваивание: " << m_serial << " <- " << other.m_serial << "\n";
        return *this; // возврат самого объекта: можно писать a = b = c
    }

    BaseModule& BaseModule::operator=(BaseModule&& other) noexcept
    {
        if (this == &other)
        {
            return *this;
        }

        m_serial = std::exchange(other.m_serial, {});
        m_name = std::exchange(other.m_name, {});
        m_durability = other.m_durability;
        m_circuit = std::move(other.m_circuit);
        return *this;
    }

    BaseModule::~BaseModule() noexcept
    {
        if (m_serial.empty())
        {
            std::cout << "[BaseModule] ~BaseModule: пустой объект (данные были перемещены)\n";
            return;
        }
        std::cout << "[BaseModule] ~BaseModule: " << m_name << " (" << m_serial << ")\n";
    }

    std::string BaseModule::Header() const
    {
        const std::string circuit = m_circuit ? m_circuit->GetCode() : "нет";
        return "[" + m_serial + "] " + m_name + " (прочность " + std::to_string(m_durability)
            + "%, контур " + circuit + ")";
    }

    std::string BaseModule::Describe() const
    {
        // GetEnergyUsage() виртуальный: вызовется версия наследника
        const std::string state = IsDestroyed() ? "Разрушен" : "Работоспособен";
        return Header() + ", потребление " + std::to_string(GetEnergyUsage()) + " ед./сутки, " + state;
    }

    void BaseModule::EnsureOperational(std::string_view action) const
    {
        if (IsDestroyed())
        {
            throw ModuleDestroyed{ m_name, action };
        }
    }

    void BaseModule::TakeDamage(int amount)
    {
        // Отрицательный урон — ошибка в программе, а не ситуация в игре: std::invalid_argument
        if (amount < 0)
        {
            throw std::invalid_argument{ "TakeDamage: урон не может быть отрицательным" };
        }

        m_durability = std::max(0, m_durability - amount);
        std::cout << "[BaseModule] Отсек \"" << m_name << "\" получил урон " << amount
            << ". Прочность: " << m_durability << "%\n";
        if (IsDestroyed())
        {
            std::cout << "[BaseModule] Отсек \"" << m_name << "\" переходит в состояние «Разрушен»\n";
        }
    }

    int BaseModule::Repair(int availableParts)
    {
        // Правило: нельзя начать ремонт, если деталей меньше стоимости ремонта
        if (availableParts < REPAIR_COST)
        {
            throw NotEnoughResource{ "детали", REPAIR_COST, static_cast<double>(availableParts) };
        }

        if (m_durability == MAX_DURABILITY)
        {
            std::cout << "[BaseModule] Отсек \"" << m_name << "\" цел, ремонт не нужен\n";
            return 0;
        }

        m_durability = std::min(MAX_DURABILITY, m_durability + REPAIR_AMOUNT);
        std::cout << "[BaseModule] Отсек \"" << m_name << "\" отремонтирован. Прочность: "
            << m_durability << "%, потрачено деталей: " << REPAIR_COST << "\n";
        return REPAIR_COST;
    }

    bool BaseModule::operator==(const BaseModule& other) const
    {
        return m_durability == other.m_durability && m_serial == other.m_serial;
    }

    std::strong_ordering BaseModule::operator<=>(const BaseModule& other) const
    {
        if (const auto byDurability = m_durability <=> other.m_durability; byDurability != 0)
        {
            return byDurability;
        }
        return m_serial <=> other.m_serial;
    }

    std::ostream& operator<<(std::ostream& out, const BaseModule& module)
    {
        return out << module.Describe(); // позднее связывание внутри статически выбранного оператора
    }

    void BaseModule::RenameCircuit(std::string_view code)
    {
        if (m_circuit)
        {
            m_circuit->Rename(code);
        }
    }

    void BaseModule::ReportToCircuit() const
    {
        if (m_circuit)
        {
            // this: отсек передаёт контуру сам себя
            m_circuit->ReportModule(*this);
        }
    }

} // namespace space_station
