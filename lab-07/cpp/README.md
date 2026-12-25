# ЛР 7, часть 1. Контейнеры, алгоритмы и лямбда-функции в C++

Продолжение ЛР 6 (космическая станция): хранение объектов переведено на контейнеры
стандартной библиотеки, ручные циклы заменены алгоритмами, поведение передаётся лямбдами.
Стандарт — C++20.

## Что нового

- `module_registry.*` — `ModuleRegistry`: `std::vector<std::unique_ptr<BaseModule>>` с отсеками всех видов; сортировка, поиск, минимум и максимум, удаление разрушенных, захват `[this]`.
- `expedition.*` — `std::array` с добычей по зонам, `std::map` с добычей по выжившим (`LootLog`), функция `TotalSupplies(std::span<const Supplies>)`.
- `survivor.*` — выживший; экипаж хранится в `std::vector<Survivor>`.
- `ship_visit.*` — `std::variant<PirateRaid, TradeOffer, RescueOffer>` и его обработка через `std::visit`.
- `ration_calculator.hpp` — правило пайка в поле `std::function<Supplies(int)>`.
- `ship_signal.*` — сигналы сравниваются через `==`, очередь кораблей хранится в `std::list`.
- `module_search.cpp`, `module_group.hpp` — циклы заменены на `std::ranges::find_if`, `count_if`, `move`.
- `main.cpp` — демонстрация по пунктам задания, обобщённые лямбды `printAll` и `printPointers`.

Ни одного `new` и `delete`.

## Сборка и запуск (из папки `lab-07/cpp`)

MSVC (Developer Command Prompt for Visual Studio):

```
cl /std:c++20 /EHsc /W4 *.cpp /Fe:lab07.exe
lab07.exe
```

GCC / MinGW:

```
g++ -std=c++20 -Wall -Wextra *.cpp -o lab07
./lab07
```
