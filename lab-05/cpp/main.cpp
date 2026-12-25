#include <clocale>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "base_module.hpp"
#include "defense_module.hpp"
#include "i_activatable.hpp"
#include "life_support_module.hpp"
#include "oxygen_tank.hpp"
#include "power_circuit.hpp"
#include "ration_policy.hpp"
#include "ship_signal.hpp"
#include "space_station.hpp"
#include "station_errors.hpp"
#include "storage_module.hpp"

// Псевдоним пространства имен используется только в main.cpp
// (в .hpp файлах using namespace запрещен)
using namespace space_station;

namespace
{

    void PrintSection(const std::string& title)
    {
        std::cout << "\n--- " << title << " ---\n";
    }

    // Работает только через интерфейс: не знает ни про жизнеобеспечение, ни про щиты.
    // Появится новый вид включаемой системы — функция заработает с ним без изменений.
    // Здесь понятно, что делать с нехваткой энергии или разрушенным отсеком:
    // пропустить систему и включать следующие.
    void PowerUpSystems(const std::vector<IActivatable*>& systems, int& stationEnergy)
    {
        std::cout << "Энергии на станции: " << stationEnergy << "\n";
        for (IActivatable* system : systems)
        {
            std::cout << "Включение: " << system->GetSystemName() << " (нужно " << system->GetActivationCost()
                << " ед.)\n";
            try
            {
                system->Activate(stationEnergy);
            }
            catch (const NotEnoughResource& error) // частные типы — первыми
            {
                std::cout << "  [пропущено] " << error.what() << "\n";
            }
            catch (const ModuleDestroyed& error)
            {
                std::cout << "  [пропущено] " << error.what() << "\n";
            }
        }

        int active = 0;
        for (const IActivatable* system : systems)
        {
            active += system->IsActive() ? 1 : 0;
        }
        std::cout << "Включено систем: " << active << " из " << systems.size() << ", энергии осталось: "
            << stationEnergy << "\n";
    }

    // Проверка типа во время выполнения: включить можно только то, что реализует IActivatable
    void TryActivate(BaseModule& module, int& stationEnergy)
    {
        if (auto* activatable = dynamic_cast<IActivatable*>(&module))
        {
            std::cout << module.GetName() << ": реализует IActivatable, включаем\n";
            activatable->Activate(stationEnergy);
        }
        else
        {
            std::cout << module.GetName() << ": пассивный отсек, включать нечего\n";
        }
    }

} // namespace

int main()
{
#ifdef _WIN32
    // Установка кодовой страницы UTF-8 для корректного отображения кириллицы в консоли Windows
    std::system("chcp 65001 > nul");
#endif
    std::setlocale(LC_ALL, "Russian");

    std::cout << "=== СТАРТ ДЕМОНСТРАЦИОННОЙ ПРОГРАММЫ КОСМИЧЕСКОЙ СТАНЦИИ (ЛР 5, ПОЛИМОРФИЗМ) ===\n";

    const std::shared_ptr<OxygenTank> mainTank = std::make_shared<OxygenTank>(200, 100.0);

    // ==========================================
    // ПУНКТЫ 1–3: интерфейс, код через интерфейс, множественное наследование
    // ==========================================
    PrintSection("1–3. ИНТЕРФЕЙС IActivatable: ВКЛЮЧЕНИЕ СИСТЕМ БЕЗ ЗНАНИЯ ИХ КЛАССОВ");
    {
        LifeSupportModule habitat{ "Жилой отсек", std::make_shared<PowerCircuit>("H-1", 20) };
        habitat.ConnectOxygenTank(mainTank);
        DefenseModule bowTurret{ "Носовая турель", std::make_shared<PowerCircuit>("D-1", 30), 70 };
        DefenseModule sternTurret{ "Кормовая турель", std::make_shared<PowerCircuit>("D-2", 30), 40 };

        std::cout << "\n[Множественное наследование: один объект — и отсек, и включаемая система]\n";
        const BaseModule& asModule = bowTurret;   // часть BaseModule: состояние и поведение отсека
        const IActivatable& asSystem = bowTurret; // часть IActivatable: контракт включения
        std::cout << "Как BaseModule:   " << asModule.GetSerial() << ", прочность " << asModule.GetDurability() << "%\n";
        std::cout << "Как IActivatable: " << asSystem.GetSystemName() << ", включение стоит "
            << asSystem.GetActivationCost() << " ед.\n";

        std::cout << "\n[PowerUpSystems получает только IActivatable*]\n";
        int energy = 10;
        const std::vector<IActivatable*> systems{ &habitat, &bowTurret, &sternTurret };
        PowerUpSystems(systems, energy);

        std::cout << "\n[Состояние после включения]\n";
        std::cout << "  " << habitat.Describe() << "\n";
        std::cout << "  " << bowTurret.Describe() << "\n";
        std::cout << "  " << sternTurret.Describe() << "\n";
        std::cout << "Выход из блока\n";
    }

    // ==========================================
    // ПУНКТ 4: Раннее и позднее связывание
    // ==========================================
    PrintSection("4. РАННЕЕ И ПОЗДНЕЕ СВЯЗЫВАНИЕ");
    {
        const std::unique_ptr<BaseModule> module =
            std::make_unique<DefenseModule>("Турель-3", std::make_shared<PowerCircuit>("D-3", 30), 50);
        std::cout << "Объект — DefenseModule, указатель — std::unique_ptr<BaseModule>\n";
        std::cout << "module->GetKind()  (невиртуальный, по типу указателя): " << module->GetKind() << "\n";
        std::cout << "module->Describe() (виртуальный, по типу объекта):     " << module->Describe() << "\n";

        const auto& defense = static_cast<const DefenseModule&>(*module);
        std::cout << "Через ссылку DefenseModule& GetKind(): " << defense.GetKind() << "\n";
        std::cout << "Выход из блока\n";
    }

    // ==========================================
    // ПУНКТ 5: dynamic_cast
    // ==========================================
    PrintSection("5. ПРОВЕРКА ТИПА ВО ВРЕМЯ ВЫПОЛНЕНИЯ: dynamic_cast<IActivatable*>");
    {
        auto habitat = std::make_unique<LifeSupportModule>("Оранжерея", std::make_shared<PowerCircuit>("H-2", 20));
        habitat->ConnectOxygenTank(mainTank);

        std::vector<std::unique_ptr<BaseModule>> modules{};
        modules.push_back(std::move(habitat));
        modules.push_back(std::make_unique<StorageModule>("Склад деталей", std::make_shared<PowerCircuit>("S-1", 10), 20, 4));
        modules.push_back(std::make_unique<DefenseModule>("Турель-4", std::make_shared<PowerCircuit>("D-4", 30), 60));

        int energy = 20;
        std::cout << "\nЭнергии: " << energy << "\n";
        for (const std::unique_ptr<BaseModule>& module : modules)
        {
            TryActivate(*module, energy);
        }
        std::cout << "Энергии осталось: " << energy << "\n";
        std::cout << "Выход из блока\n";
    }

    // ==========================================
    // ПУНКТ 6: Конфигурирование объекта поведения
    // ==========================================
    PrintSection("6. КОНФИГУРИРОВАНИЕ: ПРАВИЛО ПАЙКА СТАНЦИИ (IRationPolicy)");
    {
        std::cout << "[Статическое: правило задаётся при создании]\n";
        SpaceStation station{ "Мир-3", "Центральный узел", 4, 30, std::make_unique<NormalRation>() };
        station.ConnectOxygenTank(mainTank);
        station.ActivateStation();
        station.RunDay();
        station.RunDay();

        std::cout << "\n[Динамическое: запасы тают — переход на режим экономии]\n";
        station.SetRationPolicy(std::make_unique<EmergencyRation>());
        station.RunDay();
        std::cout << "Класс SpaceStation не менялся: расход изменился за счёт другого объекта поведения\n";
        std::cout << "Выход из блока\n";
    }

    // ==========================================
    // ПУНКТ 7: Исключения
    // ==========================================
    PrintSection("7. ИСКЛЮЧЕНИЯ: ПРАВИЛА СТАНЦИИ");
    {
        StorageModule storage{ "Склад", std::make_shared<PowerCircuit>("S-2", 10), 20, 4 };
        DefenseModule turret{ "Турель-5", std::make_shared<PowerCircuit>("D-5", 30), 80 };

        std::cout << "\n[Ремонт: на складе 4 детали, два повреждённых отсека]\n";
        turret.TakeDamage(40);
        storage.TakeDamage(20);
        for (BaseModule* module : { static_cast<BaseModule*>(&turret), static_cast<BaseModule*>(&storage) })
        {
            try // защищённый блок
            {
                const int spent = module->Repair(storage.GetParts());
                storage.TakeParts(spent);
            }
            catch (const NotEnoughResource& error)
            {
                std::cout << "Ремонт «" << module->GetName() << "» отложен до экспедиции: " << error.what() << "\n";
            }
        }
        std::cout << "Деталей на складе: " << storage.GetParts() << "\n";

        std::cout << "\n[Сценарий «пираты»: энергии 0, защита не срабатывает]\n";
        const ShipSignal signal = ParseShipSignal("PIRATE|Чёрная комета|провизия");
        std::cout << "Сигнал: " << DescribeShipKind(signal.kind) << " «" << signal.callSign << "»\n";
        int energy = 0;
        int food = 20;
        try
        {
            turret.Activate(energy);
            std::cout << "Пираты отступили\n";
        }
        catch (const NotEnoughResource& error)
        {
            // Здесь понятно, что делать: щит не поднят, пираты забирают провизию
            food /= 2;
            std::cout << error.what() << " — пираты забрали половину провизии, осталось " << food << "\n";
        }
        std::cout << "Энергия не изменилась (строгая гарантия): " << energy << ", щит поднят: " << std::boolalpha
            << turret.IsActive() << "\n";

        std::cout << "\n[Успех после пополнения энергии]\n";
        energy = 12;
        try
        {
            turret.Activate(energy);
            std::cout << "Пираты отступили\n";
        }
        catch (const NotEnoughResource& error)
        {
            std::cout << error.what() << "\n";
        }

        std::cout << "\n[Разрушенный отсек не работает]\n";
        turret.TakeDamage(100);
        try
        {
            turret.Activate(energy);
        }
        catch (const NotEnoughResource& error) // от частного к общему
        {
            std::cout << "Нехватка: " << error.what() << "\n";
        }
        catch (const ModuleDestroyed& error)
        {
            std::cout << error.what() << " — отсек поставлен в очередь на ремонт\n";
        }
        catch (const StationError& error)
        {
            std::cout << "Нарушение правил станции: " << error.what() << "\n";
        }

        std::cout << "\n[Модуль без баллона: общий тип StationError]\n";
        LifeSupportModule empty{ "Аварийный отсек", std::make_shared<PowerCircuit>("E-1", 20) };
        try
        {
            empty.Activate(energy);
        }
        catch (const NotEnoughResource& error)
        {
            std::cout << "Нехватка: " << error.what() << "\n";
        }
        catch (const StationError& error)
        {
            std::cout << "Нарушение правил станции: " << error.what() << ". Энергия не списана: " << energy << "\n";
        }

        std::cout << "\n[Провизии не хватает: станция переходит на экономию и пробует снова]\n";
        const std::shared_ptr<OxygenTank> reserveTank = std::make_shared<OxygenTank>(100, 50.0);
        SpaceStation outpost{ "Форпост-1", "Узел Ф-1", 3, 4, std::make_unique<NormalRation>() };
        outpost.ConnectOxygenTank(reserveTank);
        outpost.ActivateStation();
        try
        {
            outpost.RunDay();
        }
        catch (const NotEnoughResource& error)
        {
            std::cout << error.what() << "\n";
            outpost.SetRationPolicy(std::make_unique<EmergencyRation>());
            outpost.RunDay();
        }

        std::cout << "\n[Ошибка программиста: отрицательный урон — std::invalid_argument]\n";
        try
        {
            storage.TakeDamage(-5);
        }
        catch (const StationError& error)
        {
            std::cout << "Нарушение правил станции: " << error.what() << "\n";
        }
        catch (const std::exception& error) // общий тип — последним
        {
            std::cout << "Ошибка в программе: " << error.what() << "\n";
        }

        std::cout << "\nВыход из блока\n";
    }

    std::cout << "\n=== КОНЕЦ ПРОГРАММЫ ===\n";
    return 0;
}
