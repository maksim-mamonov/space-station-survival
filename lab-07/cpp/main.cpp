#include <algorithm>
#include <clocale>
#include <cstdlib>
#include <iostream>
#include <iterator>
#include <list>
#include <memory>
#include <ranges>
#include <span>
#include <string>
#include <variant>
#include <vector>
#include "defense_module.hpp"
#include "expedition.hpp"
#include "life_support_module.hpp"
#include "module_registry.hpp"
#include "oxygen_tank.hpp"
#include "power_circuit.hpp"
#include "ration_calculator.hpp"
#include "ration_policy.hpp"
#include "ship_signal.hpp"
#include "ship_visit.hpp"
#include "storage_module.hpp"
#include "supplies.hpp"
#include "survivor.hpp"

// Псевдоним пространства имен используется только в main.cpp
// (в .hpp файлах using namespace запрещен)
using namespace space_station;

namespace
{

    void PrintSection(const std::string& title)
    {
        std::cout << "\n--- " << title << " ---\n";
    }

    // Обобщённая лямбда: параметр auto, поэтому подходит любой контейнер,
    // элементы которого умеют печататься через operator<<
    const auto printAll = [](const std::string& title, const auto& container) {
        std::cout << title << ":\n";
        for (const auto& element : container)
        {
            std::cout << "  " << element << "\n";
        }
    };

    // Шаблонная лямбда C++20: принимает только std::vector, тип элемента назван T
    const auto printPointers = []<typename T>(const std::string& title, const std::vector<T*>& pointers) {
        std::cout << title << " (" << pointers.size() << "):\n";
        for (const T* pointer : pointers)
        {
            std::cout << "  " << *pointer << "\n";
        }
    };

    ModuleRegistry CreateModules(const std::shared_ptr<OxygenTank>& tank)
    {
        ModuleRegistry registry{};

        auto habitat = std::make_unique<LifeSupportModule>("Жилой отсек", std::make_shared<PowerCircuit>("H-1", 20));
        habitat->ConnectOxygenTank(tank);
        habitat->TakeDamage(45);
        registry.Add(std::move(habitat));

        auto bowTurret = std::make_unique<DefenseModule>("Турель носовая", std::make_shared<PowerCircuit>("D-1", 30), 70);
        bowTurret->TakeDamage(80);
        registry.Add(std::move(bowTurret));

        registry.Add(std::make_unique<StorageModule>("Склад", std::make_shared<PowerCircuit>("S-1", 10), 20, 6));

        auto sternTurret = std::make_unique<DefenseModule>("Турель кормовая", std::make_shared<PowerCircuit>("D-2", 30), 40);
        sternTurret->TakeDamage(100);
        registry.Add(std::move(sternTurret));

        return registry;
    }

    void ShowContainers()
    {
        PrintSection("1. КОНТЕЙНЕРЫ: array, list, map, span");

        printAll("std::array — добыча по зонам", ZoneLoot());
        std::cout << "LootOf(Zone::eAsteroid): " << LootOf(Zone::eAsteroid) << "\n";

        std::list<ShipSignal> docking{
            ParseShipSignal("TRADER|Меркурий|детали"),
            ParseShipSignal("PIRATE|Чёрная комета|провизия"),
            ParseShipSignal("RESCUE|Надежда|энергия"),
        };
        printAll("std::list — очередь кораблей к шлюзу", docking);

        // std::find ищет равный элемент через operator==; из середины списка удаляем без сдвига остальных
        const auto pirate = std::ranges::find(docking, ParseShipSignal("PIRATE|Чёрная комета|провизия"));
        if (pirate != docking.end())
        {
            std::cout << "std::find нашёл: " << *pirate << " — отогнан, удаляем из середины\n";
            docking.erase(pirate); // итератор pirate после этой строки не используется
        }
        printAll("Очередь после erase", docking);

        LootLog log{};
        log.Add("Орлова", LootOf(Zone::eWreckage));
        log.Add("Ветров", LootOf(Zone::eCargoContainer));
        log.Add("Орлова", LootOf(Zone::eAsteroid)); // вторая вылазка прибавляется к первой
        std::cout << "std::map — добыча по выжившим (обход по алфавиту):\n";
        for (const auto& [name, loot] : log.GetRecords())
        {
            std::cout << "  " << name << ": " << loot << "\n";
        }
        std::cout << "Есть ли в журнале Громов: " << std::boolalpha << log.Contains("Громов") << "\n";

        const std::vector<Supplies> usage{ Supplies{ 8, 8 }, Supplies{ 8, 6 }, Supplies{ 6, 4 }, Supplies{ 6, 3 } };
        std::cout << "std::span — TotalSupplies для разных источников:\n";
        std::cout << "  весь вектор расхода:   " << TotalSupplies(usage) << "\n";
        std::cout << "  первые двое суток:     " << TotalSupplies(std::span{ usage }.first(2)) << "\n";
        std::cout << "  std::array зон:        " << TotalSupplies(ZoneLoot()) << "\n";
    }

    void ShowRegistry()
    {
        PrintSection("1–2. std::vector<std::unique_ptr<BaseModule>>: СОРТИРОВКА, ПОИСК, УДАЛЕНИЕ");

        const std::shared_ptr<OxygenTank> tank = std::make_shared<OxygenTank>(200, 100.0);
        ModuleRegistry registry = CreateModules(tank);

        std::cout << "\nОтсеки в порядке добавления:\n";
        for (const auto& module : registry.GetModules())
        {
            std::cout << "  " << *module << "\n"; // виртуальный Describe() настоящего типа
        }

        registry.SortByDurability();
        printAll("std::sort по прочности", registry.GetNames()); // имена собраны std::transform
        registry.SortByName();
        printAll("std::sort по названию", registry.GetNames());

        if (const BaseModule* found = registry.FindByPrefix("Турель"))
        {
            std::cout << "std::find_if, название начинается с «Турель»: " << found->GetName() << "\n";
        }
        std::cout << "FindByPrefix(\"Оранжерея\") вернул nullptr: " << (registry.FindByPrefix("Оранжерея") == nullptr) << "\n";
        if (const BaseModule* weakest = registry.MostDamaged())
        {
            std::cout << "std::min_element, самый повреждённый: " << weakest->GetName() << ", "
                << weakest->GetDurability() << "%\n";
        }
        if (const BaseModule* strongest = registry.MostDurable())
        {
            std::cout << "std::max_element, самый прочный: " << strongest->GetName() << ", "
                << strongest->GetDurability() << "%\n";
        }

        std::cout << "std::any_of, есть разрушенные: " << registry.HasDestroyed() << "\n";
        const std::size_t removed = registry.RemoveDestroyed();
        std::cout << "std::erase_if: списано отсеков " << removed << ", осталось " << registry.Size()
            << ", есть разрушенные: " << registry.HasDestroyed() << "\n";

        std::cout << "\n[Захват this: лямбда в методе читает поле m_repairThreshold]\n";
        std::cout << "Порог 60%: требуют ремонта " << registry.CountNeedingRepair() << "\n";
        registry.SetRepairThreshold(30);
        std::cout << "Порог 30%: требуют ремонта " << registry.CountNeedingRepair() << "\n";
        registry.SetRepairThreshold(60);
        printPointers("std::copy_if, подборка на ремонт", registry.SelectNeedingRepair());
        std::cout << "\n";
    }

    std::vector<Survivor> CreateCrew()
    {
        return {
            { "Орлова", "инженер", 90, Status::eHealthy },
            { "Ветров", "пилот", 35, Status::eWounded },
            { "Громов", "охранник", 0, Status::eDead },
            { "Белова", "врач", 60, Status::eHealthy },
            { "Котов", "техник", 20, Status::eWounded },
        };
    }

    void ShowCrewAlgorithms()
    {
        PrintSection("2. АЛГОРИТМЫ НАД ЭКИПАЖЕМ: copy, copy_if, remove, remove_if, transform, views");

        std::vector<Survivor> crew = CreateCrew();
        printAll("Экипаж", crew);

        std::vector<Survivor> snapshot{};
        std::ranges::copy(crew, std::back_inserter(snapshot)); // состояние на начало суток

        // Правило: погибшие выбывают. remove_if только переставляет, удаляет erase
        const auto dead = std::ranges::remove_if(crew, [](const Survivor& survivor) {
            return survivor.status == Status::eDead;
        });
        crew.erase(dead.begin(), dead.end());
        std::cout << "std::remove_if + erase: живых " << crew.size() << ", в копии на начало суток "
            << snapshot.size() << "\n";

        // Правило: в экспедицию идут только здоровые
        std::vector<Survivor> ready{};
        std::ranges::copy_if(crew, std::back_inserter(ready), [](const Survivor& survivor) {
            return survivor.status == Status::eHealthy;
        });
        printAll("std::copy_if, готовы к экспедиции", ready);

        std::vector<std::string> watch{ "Орлова", "Котов", "Белова", "Котов" };
        watch.erase(std::remove(watch.begin(), watch.end(), "Котов"), watch.end()); // ранен, снят с вахт
        printAll("std::remove + erase, вахты без Котова", watch);

        std::vector<int> missingHealth{};
        std::ranges::transform(crew, std::back_inserter(missingHealth), [](const Survivor& survivor) {
            return Survivor::MAX_HEALTH - survivor.health;
        });
        printAll("std::transform, сколько здоровья восстановить", missingHealth);

        // Представления ленивые: фильтр и преобразование работают при обходе, копий нет
        const auto isWounded = [](const Survivor& survivor) { return survivor.status == Status::eWounded; };
        const auto nameOf = [](const Survivor& survivor) { return survivor.name; };
        std::cout << "views::filter | views::transform, в медотсек:\n";
        for (const std::string& name : crew | std::views::filter(isWounded) | std::views::transform(nameOf))
        {
            std::cout << "  " << name << "\n";
        }
    }

    void ShowVisits()
    {
        PrintSection("3. std::variant И std::visit: ВИЗИТЫ КОРАБЛЕЙ");

        const std::vector<ShipVisit> visits{
            PirateRaid{ 40, Supplies{ 0, 6 } },
            TradeOffer{ Supplies{ 0, 0, 4 }, Supplies{ 0, 0, 0, 10 } },
            TradeOffer{ Supplies{ 0, 0, 9 }, Supplies{ 20 } },
            RescueOffer{ 15 },
        };

        Supplies stock{ 60, 20, 7, 8 };
        std::cout << "Запас: " << stock << "\n";
        for (const ShipVisit& visit : visits)
        {
            std::cout << "  " << ResolveVisit(visit, stock) << "\n";
        }
        std::cout << "Запас: " << stock << "\n";

        // Обобщённая лямбда в std::visit: один код для всех типов, поле damage есть только у пиратов
        int totalDamage = 0;
        for (const ShipVisit& visit : visits)
        {
            std::visit([&totalDamage](const auto& concrete) {
                if constexpr (requires { concrete.damage; })
                {
                    totalDamage += concrete.damage;
                }
            }, visit);
        }
        std::cout << "Суммарный урон за все визиты: " << totalDamage << "\n";
        std::cout << "Первый визит — пираты: " << (std::get_if<PirateRaid>(&visits.front()) != nullptr) << "\n";
    }

    void ShowCapture()
    {
        PrintSection("5. ЗАХВАТ ПО ЗНАЧЕНИЮ И ПО ССЫЛКЕ");

        const std::vector<Survivor> crew = CreateCrew();
        int minHealth = 50;

        const auto byValue = [minHealth](const Survivor& survivor) { return survivor.health >= minHealth; };
        const auto byReference = [&minHealth](const Survivor& survivor) { return survivor.health >= minHealth; };
        std::cout << "minHealth = 50: по значению " << std::ranges::count_if(crew, byValue)
            << ", по ссылке " << std::ranges::count_if(crew, byReference) << "\n";

        minHealth = 80; // лямбды уже созданы
        std::cout << "minHealth = 80: по значению " << std::ranges::count_if(crew, byValue)
            << " (копия, всё ещё 50), по ссылке " << std::ranges::count_if(crew, byReference)
            << " (видит 80)\n";
    }

    void ShowFunctionField()
    {
        PrintSection("6. std::function В ПОЛЕ: ПРАВИЛО ПАЙКА");

        const int crew = 4;
        RationCalculator calculator{ [](int people) { return Supplies{ 2, 2 } * people; } };
        std::cout << "Обычный паёк:            " << calculator.DailyUsage(crew) << "\n";

        calculator.SetRule([](int people) { return Supplies{ 1, 1 } * people; });
        std::cout << "Режим экономии:          " << calculator.DailyUsage(crew) << "\n";

        // Провизии осталось мало: на всех не больше limit. Захват по значению — лямбда живёт в поле
        // дольше этой переменной, ссылка бы повисла
        const int foodLimit = 3;
        calculator.SetRule([foodLimit](int people) { return Supplies{ people, std::min(people, foodLimit) }; });
        std::cout << "Последние запасы:        " << calculator.DailyUsage(crew) << "\n";

        // Объект поведения из ЛР 5 тоже помещается в std::function через лямбду
        calculator.SetRule([policy = NormalRation{}](int people) {
            return Supplies{ static_cast<int>(policy.OxygenPerDay(people)), policy.FoodPerDay(people) };
        });
        std::cout << "NormalRation через лямбду: " << calculator.DailyUsage(crew) << "\n";
    }

    void ShowGenericLambda()
    {
        PrintSection("7. ОБОБЩЁННАЯ ЛЯМБДА printAll");

        printAll("std::vector<int>", std::vector<int>{ 3, 1, 2 });
        printAll("std::list<std::string>", std::list<std::string>{ "шлюз", "мостик" });
        printAll("std::array<Supplies, 3>", ZoneLoot());
    }

} // namespace

int main()
{
#ifdef _WIN32
    // Установка кодовой страницы UTF-8 для корректного отображения кириллицы в консоли Windows
    std::system("chcp 65001 > nul");
#endif
    std::setlocale(LC_ALL, "Russian");

    std::cout << "=== СТАРТ ДЕМОНСТРАЦИОННОЙ ПРОГРАММЫ КОСМИЧЕСКОЙ СТАНЦИИ (ЛР 7, КОНТЕЙНЕРЫ И АЛГОРИТМЫ) ===\n";

    ShowContainers();
    ShowRegistry();
    ShowCrewAlgorithms();
    ShowVisits();
    ShowCapture();
    ShowFunctionField();
    ShowGenericLambda();

    std::cout << "\n=== КОНЕЦ ПРОГРАММЫ ===\n";
    return 0;
}
