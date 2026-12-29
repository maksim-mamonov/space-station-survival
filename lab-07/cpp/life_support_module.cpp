#include "life_support_module.hpp"
#include "station_errors.hpp"
#include <iostream>
#include <sstream>
#include <utility>

namespace space_station
{

    LifeSupportModule::LifeSupportModule()
        : BaseModule{} // конструктор базового класса по умолчанию
    {
        std::cout << "[LifeSupportModule] Конструктор по умолчанию: " << GetName() << "\n";
    }

    LifeSupportModule::LifeSupportModule(std::string_view name, std::shared_ptr<PowerCircuit> circuit)
        : BaseModule{ name, std::move(circuit) } // сначала — базовая часть
    {
        std::cout << "[LifeSupportModule] Конструктор с параметрами: " << GetName() << "\n";
    }

    LifeSupportModule::LifeSupportModule(const LifeSupportModule& other)
        : BaseModule{ other } // глубокая копия базовой части
        , m_isActive{ other.m_isActive }
        , m_oxygenTank{ other.m_oxygenTank } // ссылка на тот же баллон
    {
        std::cout << "[LifeSupportModule] Конструктор копирования: " << GetName() << "\n";
    }

    LifeSupportModule::LifeSupportModule(LifeSupportModule&& other) noexcept
        : BaseModule{ std::move(other) } // забирает только базовую часть other
        , m_isActive{ std::exchange(other.m_isActive, false) }
        , m_oxygenTank{ std::move(other.m_oxygenTank) }
    {
        std::cout << "[LifeSupportModule] Конструктор перемещения: " << GetName() << "\n";
    }

    LifeSupportModule& LifeSupportModule::operator=(const LifeSupportModule& other)
    {
        if (this == &other)
        {
            std::cout << "[LifeSupportModule] Самоприсваивание пропущено\n";
            return *this;
        }

        BaseModule::operator=(other);
        m_isActive = other.m_isActive;
        m_oxygenTank = other.m_oxygenTank;
        return *this;
    }

    LifeSupportModule& LifeSupportModule::operator=(LifeSupportModule&& other) noexcept
    {
        if (this == &other)
        {
            return *this;
        }

        BaseModule::operator=(std::move(other));
        m_isActive = std::exchange(other.m_isActive, false);
        m_oxygenTank = std::move(other.m_oxygenTank);
        return *this;
    }

    LifeSupportModule::~LifeSupportModule() noexcept
    {
        std::cout << "[LifeSupportModule] ~LifeSupportModule: "
            << (GetName().empty() ? "пустой объект" : GetName()) << "\n";
        // Баллон здесь не уничтожается: weak_ptr им не владеет.
    }

    std::unique_ptr<BaseModule> LifeSupportModule::Clone() const
    {
        return std::make_unique<LifeSupportModule>(*this); // конструктор копирования
    }

    std::string LifeSupportModule::Describe() const
    {
        std::string tankInfo = "не подключён";
        if (const std::shared_ptr<OxygenTank> tank = m_oxygenTank.lock())
        {
            std::ostringstream level{};
            level << tank->GetOxygenLevel();
            tankInfo = level.str() + "% из " + std::to_string(tank->GetCapacity());
        }

        // Дополняем описание базового класса, а не заменяем его
        return BaseModule::Describe() + ", " + (m_isActive ? "включён" : "выключен")
            + ", баллон: " + tankInfo;
    }

    void LifeSupportModule::ConnectOxygenTank(const std::shared_ptr<OxygenTank>& tank)
    {
        m_oxygenTank = tank; // счётчик владельцев баллона при этом не растёт
        std::cout << "[LifeSupportModule] К модулю \"" << GetName() << "\" подключен кислородный баллон.\n";
    }

    void LifeSupportModule::StartModule()
    {
        // protected-метод базового класса: разрушенный отсек не работает (ModuleDestroyed)
        EnsureOperational("Запуск модуля");

        // Правило: нельзя запустить модуль без баллона (или если баллон уже уничтожен)
        if (m_oxygenTank.expired())
        {
            throw StationError{ "запуск «" + GetName() + "» невозможен: не подключён кислородный баллон" };
        }

        m_isActive = true;
        std::cout << "[LifeSupportModule] Модуль \"" << GetName() << "\" запущен и функционирует.\n";
    }

    void LifeSupportModule::Activate(int& stationEnergy)
    {
        // Все проверки — до изменений: при исключении ни энергия, ни модуль не меняются
        EnsureOperational("Включение жизнеобеспечения");
        if (stationEnergy < ENERGY_USAGE)
        {
            throw NotEnoughResource{ "энергия", ENERGY_USAGE, static_cast<double>(stationEnergy) };
        }

        StartModule(); // может бросить StationError — энергия ещё не списана
        stationEnergy -= ENERGY_USAGE;
        std::cout << "[LifeSupportModule] Списано " << ENERGY_USAGE << " ед. энергии, осталось " << stationEnergy << "\n";
    }

    void LifeSupportModule::Deactivate()
    {
        m_isActive = false;
        std::cout << "[LifeSupportModule] Модуль \"" << GetName() << "\" выключен\n";
    }

    void LifeSupportModule::ConsumeModuleOxygen(double amount)
    {
        if (!m_isActive)
        {
            throw StationError{ "нельзя расходовать кислород: модуль «" + GetName() + "» выключен" };
        }

        EnsureOperational("Расход кислорода");

        const std::shared_ptr<OxygenTank> tank = m_oxygenTank.lock();
        if (!tank)
        {
            throw StationError{ "баллон модуля «" + GetName() + "» уже уничтожен" };
        }

        std::cout << "[LifeSupportModule] \"" << GetName() << "\": команда баллону на расход " << amount << "%\n";
        tank->ConsumeOxygen(amount); // NotEnoughResource пролетает дальше: модуль не знает, что с ним делать
    }

} // namespace space_station
