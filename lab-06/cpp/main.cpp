#include <algorithm>
#include <clocale>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "base_module.hpp"
#include "defense_module.hpp"
#include "i_activatable.hpp"
#include "life_support_module.hpp"
#include "module_group.hpp"
#include "module_search.hpp"
#include "oxygen_tank.hpp"
#include "power_circuit.hpp"
#include "ration_policy.hpp"
#include "reserve.hpp"
#include "storage_module.hpp"
#include "supplies.hpp"

// Псевдоним пространства имен используется только в main.cpp
// (в .hpp файлах using namespace запрещен)
using namespace space_station;

namespace
{

    void PrintSection(const std::string& title)
    {
        std::cout << "\n--- " << title << " ---\n";
    }

    void PrintFound(const std::string& query, const BaseModule* module)
    {
        std::cout << "  " << query << " -> ";
        if (module != nullptr)
        {
            std::cout << *module << "\n"; // operator<< для BaseModule
        }
        else
        {
            std::cout << "не найден\n";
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

    std::cout << "=== СТАРТ ДЕМОНСТРАЦИОННОЙ ПРОГРАММЫ КОСМИЧЕСКОЙ СТАНЦИИ (ЛР 6, СТАТИЧЕСКИЙ ПОЛИМОРФИЗМ) ===\n";

    const std::shared_ptr<OxygenTank> mainTank = std::make_shared<OxygenTank>(200, 100.0);

    std::cout << "\n[Отсеки станции]\n";
    auto habitat = std::make_unique<LifeSupportModule>("Жилой отсек", std::make_shared<PowerCircuit>("H-1", 20));
    habitat->ConnectOxygenTank(mainTank);
    ModuleList modules{};
    modules.push_back(std::move(habitat));
    modules.push_back(std::make_unique<DefenseModule>("Носовая турель", std::make_shared<PowerCircuit>("D-1", 30), 70));
    modules.push_back(std::make_unique<StorageModule>("Склад", std::make_shared<PowerCircuit>("S-1", 10), 20, 6));
    modules.push_back(std::make_unique<DefenseModule>("Кормовая турель", std::make_shared<PowerCircuit>("D-2", 30), 40));

    // ==========================================
    // ПУНКТ 1: Перегрузка функций
    // ==========================================
    PrintSection("1. ПЕРЕГРУЗКА: FindModule ПО ИМЕНИ И ПО НОМЕРУ");
    PrintFound("FindModule(modules, \"Склад\")", FindModule(modules, "Склад")); // версия со string_view
    PrintFound("FindModule(modules, 2)", FindModule(modules, 2));               // версия с int
    PrintFound("FindModule(modules, \"Оранжерея\")", FindModule(modules, "Оранжерея"));

    // ==========================================
    // ПУНКТ 2: Перегрузка операторов
    // ==========================================
    PrintSection("2. ОПЕРАТОРЫ Supplies: +, +=, -, -=, *, *=, ==");
    {
        const int crew = 4;
        const Supplies perPerson{ 2, 2 }; // кислород, провизия на одного в сутки
        Supplies stock{ 60, 30, 6, 12 };
        std::cout << "Запас станции:          " << stock << "\n";

        const Supplies daily = perPerson * crew; // operator*(Supplies, int)
        std::cout << "Суточный расход на " << crew << ":   " << daily << "\n";
        std::cout << "То же через 4 * паёк:   " << (crew * perPerson) << " (operator*(int, Supplies))\n";

        Supplies week = daily;
        week *= 7;
        std::cout << "На неделю (*= 7):       " << week << "\n";
        std::cout << "Хватит на неделю: " << std::boolalpha << stock.Covers(week) << "\n";

        stock -= daily;
        std::cout << "После суток (-=):       " << stock << "\n";

        const Supplies loot{ 0, 5, 3 }; // экспедиция принесла провизию и детали
        stock += loot;
        std::cout << "Добыча экспедиции (+=): " << stock << "\n";

        const Supplies trade = stock - Supplies{ 0, 0, 3 } + Supplies{ 0, 0, 0, 10 }; // торговец: детали на энергию
        std::cout << "После обмена (-, +):    " << trade << "\n";

        std::cout << "trade == stock: " << (trade == stock) << ", trade != stock: " << (trade != stock) << "\n";
        std::cout << "daily == perPerson * 4: " << (daily == perPerson * 4) << "\n";
        // Supplies extra = 5; — не скомпилируется: конструктор explicit
    }

    PrintSection("2–3. ОПЕРАТОРЫ BaseModule: == И <=>, ВЫВОД operator<<");
    {
        modules[0]->TakeDamage(30);
        modules[1]->TakeDamage(60);
        modules[3]->TakeDamage(30);

        const BaseModule& habitatRef = *modules[0];
        const BaseModule& sternRef = *modules[3];
        std::cout << "Жилой отсек == Жилой отсек:     " << (habitatRef == *modules[0]) << "\n";
        std::cout << "Жилой отсек == Кормовая турель: " << (habitatRef == sternRef)
            << " (прочность одинаковая, номера разные)\n";
        std::cout << "Жилой отсек < Кормовая турель:  " << (habitatRef < sternRef) << " (MOD-001 < MOD-004)\n";
        std::cout << "Носовая турель < Жилой отсек:   " << (*modules[1] < habitatRef) << " (40% < 70%)\n";

        std::vector<const BaseModule*> repairQueue{};
        for (const auto& module : modules)
        {
            repairQueue.push_back(module.get());
        }
        std::sort(repairQueue.begin(), repairQueue.end(),
            [](const BaseModule* left, const BaseModule* right) { return *left < *right; });

        // ==========================================
        // ПУНКТ 3: operator<< для иерархии через ссылку на абстрактный класс
        // ==========================================
        std::cout << "\nОчередь ремонта (std::sort по operator<, вывод через operator<< для const BaseModule&):\n";
        for (const BaseModule* module : repairQueue)
        {
            std::cout << "  " << *module << "\n";
        }
    }

    // ==========================================
    // ПУНКТ 4: Шаблонная функция с концептом
    // ==========================================
    PrintSection("4. ШАБЛОННАЯ ФУНКЦИЯ DaysLeft<Numeric T>");
    {
        const NormalRation ration{};
        const int crew = 4;
        const int food = 30;

        // T = int: провизия в целых единицах
        std::cout << "Провизии " << food << " ед., расход " << ration.FoodPerDay(crew) << " в сутки: хватит на "
            << DaysLeft(food, ration.FoodPerDay(crew)) << " сут. (DaysLeft<int>)\n";

        // T = double: кислород в процентах баллона
        std::cout << "Кислорода " << mainTank->GetOxygenLevel() << "%, расход " << ration.OxygenPerDay(crew)
            << "% в сутки: хватит на " << DaysLeft(mainTank->GetOxygenLevel(), ration.OxygenPerDay(crew))
            << " сут. (DaysLeft<double>)\n";

        // Аргументы разных типов: тип указан явно, 7 приводится к double
        std::cout << "DaysLeft<double>(7, 2.5) = " << DaysLeft<double>(7, 2.5) << "\n";

        // DaysLeft(Supplies{ 10 }, Supplies{ 2 }); // не скомпилируется: Supplies — не число, концепт Numeric не выполнен
        // DaysLeft(true, true);                     // и это тоже: bool исключён из Numeric
    }

    // ==========================================
    // ПУНКТ 5: Шаблонный класс
    // ==========================================
    PrintSection("5. ШАБЛОННЫЙ КЛАСС ModuleGroup<T> requires std::derived_from<T, IActivatable>");
    {
        ModuleGroup<DefenseModule> shields{ "Щиты" };
        shields.Add(std::make_unique<DefenseModule>("Турель Щ-1", std::make_shared<PowerCircuit>("D-5", 30), 50));
        shields.Add(std::make_unique<DefenseModule>("Турель Щ-2", std::make_shared<PowerCircuit>("D-6", 30), 90));

        ModuleGroup<LifeSupportModule> lifeSupport{ "Жизнеобеспечение" };
        auto greenhouse = std::make_unique<LifeSupportModule>("Оранжерея", std::make_shared<PowerCircuit>("H-2", 20));
        greenhouse->ConnectOxygenTank(mainTank);
        lifeSupport.Add(std::move(greenhouse));

        // ModuleGroup<StorageModule> storages{ "Склады" }; // не скомпилируется: склад не реализует IActivatable

        std::cout << "\n[operator[] возвращает DefenseModule&: методы щита без dynamic_cast]\n";
        std::cout << "shields[1].GetShieldStrength() = " << shields[1].GetShieldStrength() << "\n";

        std::cout << "\n[Обычные методы: ActivateAll, CountActive]\n";
        int energy = 8;
        lifeSupport.ActivateAll(energy);
        shields.ActivateAll(energy);
        std::cout << "Щиты: включено " << shields.CountActive() << " из " << shields.Size() << ", энергии осталось "
            << energy << "\n";

        std::cout << "\n[Шаблонный метод CountIf<Pred>: щиты мощнее 60 ед.]\n";
        const std::size_t strong = shields.CountIf([](const DefenseModule& shield) { return shield.GetShieldStrength() > 60; });
        std::cout << "Мощных щитов: " << strong << "\n";

        std::cout << "\n[Шаблонный метод TakeAll<U>: общая группа ModuleGroup<IActivatable>]\n";
        ModuleGroup<IActivatable> allSystems{ "Все системы" };
        allSystems.TakeAll(shields);      // U = DefenseModule
        allSystems.TakeAll(lifeSupport);  // U = LifeSupportModule
        // shields.TakeAll(allSystems);   // не скомпилируется: IActivatable — не наследник DefenseModule
        std::cout << "В общей группе: " << allSystems.Size() << ", в группе щитов: " << shields.Size()
            << ", в группе жизнеобеспечения: " << lifeSupport.Size() << "\n";
        std::cout << "allSystems[2] — IActivatable&: " << allSystems[2].GetSystemName() << ", включена: "
            << allSystems[2].IsActive() << "\n";
        std::cout << "Выход из блока\n";
    }

    std::cout << "\n=== КОНЕЦ ПРОГРАММЫ ===\n";
    return 0;
}
