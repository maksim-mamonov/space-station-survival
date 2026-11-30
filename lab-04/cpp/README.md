# ЛР 4, часть 1. Наследование в C++

Продолжение ЛР 3 (космическая станция). Появилась иерархия отсеков станции:
абстрактный класс `BaseModule` и два наследника — `LifeSupportModule` (модуль
жизнеобеспечения из ЛР 2–3) и `DefenseModule` (защитный отсек, `final`).

## Файлы

- `base_module.hpp` / `base_module.cpp` — абстрактный отсек: серийный номер, имя, прочность, энергоконтур. Чисто виртуальные `GetEnergyUsage()` и `Clone()`, виртуальный `Describe()`, виртуальный деструктор, статический генератор серийных номеров, protected-методы `Header()` и `EnsureOperational()`.
- `life_support_module.hpp` / `life_support_module.cpp` — модуль жизнеобеспечения; баллон хранится как `std::weak_ptr` (агрегация). `Describe()` дополняет версию базового класса.
- `defense_module.hpp` / `defense_module.cpp` — защитный отсек (`final`); `Describe()` заменяет версию базового класса полностью.
- `power_circuit.hpp` / `power_circuit.cpp` — энергоконтур отсека, вложенный объект для глубокой копии.
- `ship_signal.hpp` / `ship_signal.cpp` — разбор радиосигналов кораблей (`std::string`: `find`, `substr`, сравнение, конкатенация).
- `oxygen_tank.hpp` / `oxygen_tank.cpp` — кислородный баллон (без изменений с ЛР 3).
- `space_station.hpp` / `space_station.cpp` — станция; модуль жизнеобеспечения — поле по значению (композиция).
- `main.cpp` — демонстрация всех пунктов задания.

## Сборка и запуск (из папки `lab-04/cpp`)

GCC / MinGW:

```
g++ -std=c++17 -Wall -Wextra *.cpp -o lab04
./lab04
```

MSVC (Developer Command Prompt for Visual Studio):

```
cl /std:c++17 /EHsc *.cpp /Fe:lab04.exe
lab04.exe
```
