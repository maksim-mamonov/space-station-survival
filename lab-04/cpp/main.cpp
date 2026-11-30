#include <clocale>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "base_module.hpp"
#include "defense_module.hpp"
#include "life_support_module.hpp"
#include "oxygen_tank.hpp"
#include "power_circuit.hpp"
#include "ship_signal.hpp"
#include "space_station.hpp"

// Псевдоним пространства имен используется только в main.cpp
// (в .hpp файлах using namespace запрещен)
using namespace space_station;

namespace
{

    void PrintSection(const std::string& title)
    {
        std::cout << "\n--- " << title << " ---\n";
    }

} // namespace

int main()
{
#ifdef _WIN32
    // Установка кодовой страницы UTF-8 для корректного отображения кириллицы в консоли Windows
    std::system("chcp 65001 > nul");
#endif
    std::setlocale(LC_ALL, "Russian");

    std::cout << "=== СТАРТ ДЕМОНСТРАЦИОННОЙ ПРОГРАММЫ КОСМИЧЕСКОЙ СТАНЦИИ (ЛР 4, НАСЛЕДОВАНИЕ) ===\n";

    // BaseModule abstractModule{ "Отсек", circuit }; — не скомпилируется:
    // класс абстрактный, а его конструкторы protected.

    // ==========================================
    // ПУНКТ 1: Порядок вызова конструкторов и деструкторов
    // ==========================================
    PrintSection("1. ПОРЯДОК КОНСТРУКТОРОВ И ДЕСТРУКТОРОВ");
    {
        LifeSupportModule module{ "Отсек А-1", std::make_shared<PowerCircuit>("A-1", 20) };
        std::cout << "Выход из блока\n";
    }

    // ==========================================
    // ПУНКТ 2: Виды конструкторов
    // ==========================================
    PrintSection("2. КОНСТРУКТОРЫ: ПО УМОЛЧАНИЮ, С ПАРАМЕТРАМИ, КОПИРОВАНИЯ, ПЕРЕМЕЩЕНИЯ");
    {
        std::cout << "[по умолчанию]\n";
        LifeSupportModule defaultModule{};

        std::cout << "[с параметрами]\n";
        LifeSupportModule original{ "Отсек Б-2", std::make_shared<PowerCircuit>("B-2", 20) };

        std::cout << "[копирования]\n";
        LifeSupportModule copy{ original };

        std::cout << "[перемещения]\n";
        LifeSupportModule moved{ std::move(original) };

        std::cout << "После перемещения: moved = " << moved.GetSerial()
            << ", у original серийный номер пуст: " << std::boolalpha << original.GetSerial().empty() << "\n";
        std::cout << "Выход из блока (объекты уничтожаются в обратном порядке)\n";
    }

    // ==========================================
    // ПУНКТ 3: Виртуальный деструктор
    // ==========================================
    PrintSection("3. УНИЧТОЖЕНИЕ НАСЛЕДНИКА ЧЕРЕЗ std::unique_ptr<BaseModule>");
    {
        std::unique_ptr<BaseModule> module =
            std::make_unique<DefenseModule>("Турель-1", std::make_shared<PowerCircuit>("D-1", 30), 40);
        std::cout << "module.reset():\n";
        module.reset();
        std::cout << "Сначала ~DefenseModule, затем ~BaseModule: деструктор базы виртуальный\n";
    }

    // ==========================================
    // ПУНКТ 4: Поверхностная копия — общий баллон (std::shared_ptr / weak_ptr)
    // ==========================================
    PrintSection("4. ПОВЕРХНОСТНАЯ КОПИЯ: КОПИЯ ДЕЛИТ БАЛЛОН С ОРИГИНАЛОМ");
    {
        const std::shared_ptr<OxygenTank> sharedTank = std::make_shared<OxygenTank>(150, 100.0);
        LifeSupportModule original{ "Отсек В-3", std::make_shared<PowerCircuit>("C-3", 20) };
        original.ConnectOxygenTank(sharedTank);
        original.StartModule();

        LifeSupportModule copy{ original };
        std::cout << "Расход 25% через КОПИЮ:\n";
        copy.ConsumeModuleOxygen(25.0);

        std::cout << "Оригинал: " << original.Describe() << "\n";
        std::cout << "Копия:    " << copy.Describe() << "\n";
        std::cout << "Баллон один на двоих: уровень у оригинала тоже упал до "
            << sharedTank->GetOxygenLevel() << "%\n";

        // ==========================================
        // ПУНКТ 5: Глубокая копия — собственный энергоконтур
        // ==========================================
        PrintSection("5. ГЛУБОКАЯ КОПИЯ: У КОПИИ СВОЙ ЭНЕРГОКОНТУР");
        std::cout << "Переименование контура КОПИИ в C-9:\n";
        copy.RenameCircuit("C-9");
        std::cout << "Оригинал: " << original.Describe() << "\n";
        std::cout << "Копия:    " << copy.Describe() << "\n";
        std::cout << "Контур оригинала остался C-3: конструктор копирования создал новый контур\n";

        std::cout << "\n[Clone() через указатель на базовый класс]\n";
        const std::unique_ptr<BaseModule> prototype =
            std::make_unique<DefenseModule>("Турель-2", std::make_shared<PowerCircuit>("D-2", 30), 60);
        const std::unique_ptr<BaseModule> twin = prototype->Clone();
        twin->RenameCircuit("D-7");
        twin->TakeDamage(30);
        std::cout << "Прототип: " << prototype->Describe() << "\n";
        std::cout << "Клон:     " << twin->Describe() << "\n";
        std::cout << "Выход из блока\n";
    }

    // ==========================================
    // ПУНКТ 6: Переопределение методов
    // ==========================================
    PrintSection("6. ПЕРЕОПРЕДЕЛЕНИЕ Describe(): С ВЫЗОВОМ БАЗОВОГО И БЕЗ НЕГО");
    {
        const LifeSupportModule lifeSupport{ "Отсек Г-4", std::make_shared<PowerCircuit>("G-4", 20) };
        const DefenseModule defense{ "Турель-3", std::make_shared<PowerCircuit>("D-3", 30), 50 };
        std::cout << "LifeSupportModule (дополняет BaseModule::Describe): " << lifeSupport.Describe() << "\n";
        std::cout << "DefenseModule (заменяет полностью):                 " << defense.Describe() << "\n";

        std::cout << "\n[Сценарий «пираты»: защита при нулевой энергии]\n";
        int stationEnergy = 0;
        defense.Activate(stationEnergy);
        stationEnergy = 12;
        std::cout << "Энергия пополнена до " << stationEnergy << "\n";
        defense.Activate(stationEnergy);
        std::cout << "Выход из блока\n";
    }

    // ==========================================
    // ПУНКТ 7: Строки
    // ==========================================
    PrintSection("7. std::string: РАЗБОР СИГНАЛОВ КОРАБЛЕЙ");
    const std::vector<std::string> signals{
        "PIRATE|Чёрная комета|провизия",
        "RESCUE|Надежда-7|энергия",
        "TRADER|Караван-12|детали",
        "помехи в эфире",
    };
    for (const std::string& raw : signals)
    {
        const ShipSignal signal = ParseShipSignal(raw);
        std::cout << "Сигнал: \"" << raw << "\"\n";
        std::cout << "  тип: " << signal.kind << " (" << DescribeShipKind(signal.kind) << "), позывной: "
            << signal.callSign << ", требование: " << (signal.demand.empty() ? "нет" : signal.demand) << "\n";
        std::cout << "  ответ: " << BuildReply(signal, "Мир-3") << "\n";
    }

    // ==========================================
    // ПУНКТ 8: this
    // ==========================================
    PrintSection("8. this: САМОПРИСВАИВАНИЕ, ЦЕПОЧКА ПРИСВАИВАНИЙ, ПЕРЕДАЧА СЕБЯ");
    {
        LifeSupportModule first{ "Отсек Д-5", std::make_shared<PowerCircuit>("E-5", 20) };
        LifeSupportModule second{ "Отсек Д-6", std::make_shared<PowerCircuit>("E-6", 20) };
        LifeSupportModule third{ "Отсек Д-7", std::make_shared<PowerCircuit>("E-7", 20) };

        std::cout << "[first = first]\n";
        LifeSupportModule& alias = first;
        first = alias;

        std::cout << "[first = second = third] — работает, потому что operator= возвращает *this\n";
        first = second = third;
        std::cout << "first: " << first.Describe() << "\n";

        std::cout << "[ReportToCircuit(): отсек передаёт контуру *this]\n";
        first.ReportToCircuit();
        std::cout << "Выход из блока\n";
    }

    // ==========================================
    // ПУНКТ 9: Статические члены
    // ==========================================
    PrintSection("9. СТАТИЧЕСКИЕ ЧЛЕНЫ");
    std::cout << "BaseModule::GetIssuedCount() = " << BaseModule::GetIssuedCount()
        << " (серийных номеров выдано за всё время, объект для вызова не нужен)\n";

    // ==========================================
    // ПУНКТ 10: Массив указателей на базовый класс
    // ==========================================
    PrintSection("10. МАССИВ std::unique_ptr<BaseModule>: СУТКИ НА СТАНЦИИ");
    {
        const std::shared_ptr<OxygenTank> mainTank = std::make_shared<OxygenTank>(200, 100.0);

        auto lifeSupport = std::make_unique<LifeSupportModule>("Жилой отсек", std::make_shared<PowerCircuit>("H-1", 20));
        lifeSupport->ConnectOxygenTank(mainTank);
        lifeSupport->StartModule();

        std::vector<std::unique_ptr<BaseModule>> modules{};
        modules.push_back(std::move(lifeSupport));
        modules.push_back(std::make_unique<DefenseModule>("Носовая турель", std::make_shared<PowerCircuit>("D-9", 30), 70));
        modules.push_back(std::make_unique<LifeSupportModule>("Оранжерея", std::make_shared<PowerCircuit>("H-2", 20)));

        std::cout << "\n[Состояние отсеков]\n";
        int totalEnergy = 0;
        for (const std::unique_ptr<BaseModule>& module : modules)
        {
            std::cout << "  " << module->Describe() << "\n";
            totalEnergy += module->GetEnergyUsage();
        }
        std::cout << "Суммарное потребление энергии за сутки: " << totalEnergy << " ед.\n";

        std::cout << "\n[Событие: метеоритный дождь, урон всем отсекам]\n";
        modules[0]->TakeDamage(30);
        modules[1]->TakeDamage(100);
        modules[2]->TakeDamage(10);

        std::cout << "\n[Ремонт: на складе 4 детали]\n";
        int parts = 4;
        for (const std::unique_ptr<BaseModule>& module : modules)
        {
            parts -= module->Repair(parts);
        }
        std::cout << "Деталей осталось: " << parts << "\n";

        std::cout << "\n[Резервные копии отсеков через Clone()]\n";
        std::vector<std::unique_ptr<BaseModule>> backups{};
        for (const std::unique_ptr<BaseModule>& module : modules)
        {
            backups.push_back(module->Clone());
        }
        for (const std::unique_ptr<BaseModule>& backup : backups)
        {
            std::cout << "  " << backup->Describe() << "\n";
        }

        std::cout << "\n[Станция: композиция с модулем-наследником]\n";
        SpaceStation station{ "Мир-3", "Центральный узел" };
        station.ConnectOxygenTank(mainTank);
        station.ActivateStation();
        station.PerformLifeSupportCheck(10.0);

        std::cout << "\nВыход из блока: уничтожаются станция, копии и отсеки\n";
    }

    std::cout << "\n=== КОНЕЦ ПРОГРАММЫ ===\n";
    return 0;
}
