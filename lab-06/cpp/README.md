# ЛР 6, часть 1. Статический полиморфизм в C++

Продолжение ЛР 5 (космическая станция): перегрузка функций и операторов, дружественные
функции, шаблонная функция и шаблонный класс с концептами. Стандарт — C++20.

## Что нового

- `module_search.*` — перегруженная функция `FindModule`: поиск отсека по имени (`std::string_view`) и по номеру из серийного номера (`int`).
- `supplies.*` — значимый класс `Supplies` (кислород, провизия, детали, энергия): `+`/`+=`, `-`/`-=`, `*`/`*=` (в обе стороны: `daily * 4` и `4 * daily`), `==` по умолчанию; `operator<<` — дружественная функция.
- `base_module.*` — `operator==` и `operator<=>` у отсеков (очередь ремонта: прочность, затем серийный номер) и `operator<<` для `const BaseModule&`, который печатает описание настоящего типа через виртуальный `Describe()`.
- `reserve.hpp` — концепт `Numeric` и шаблонная функция `DaysLeft`: на сколько суток хватит запаса (`int` — провизия, `double` — кислород).
- `module_group.hpp` — шаблонный класс `ModuleGroup<T>` с ограничением `std::derived_from<T, IActivatable>`: обычные методы `Add`, `Size`, `operator[]`, `CountActive`, `ActivateAll`, `ReleaseAll` и шаблонные `TakeAll<U>`, `CountIf<Pred>`. Используется с `DefenseModule`, `LifeSupportModule` и `IActivatable`.
- `main.cpp` — демонстрация; недопустимые вызовы шаблонов оставлены закомментированными.

Шаблоны целиком находятся в заголовочных файлах. Ни одного `new` и `delete`.

## Сборка и запуск (из папки `lab-06/cpp`)

MSVC (Developer Command Prompt for Visual Studio):

```
cl /std:c++20 /EHsc /W4 *.cpp /Fe:lab06.exe
lab06.exe
```

GCC / MinGW:

```
g++ -std=c++20 -Wall -Wextra *.cpp -o lab06
./lab06
```
