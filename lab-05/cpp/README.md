# ЛР 5, часть 1. Полиморфизм в C++

Продолжение ЛР 4 (космическая станция). Добавлены интерфейс включаемой системы,
пассивный отсек-склад, правило пайка как объект поведения и исключения предметной области.

## Что нового

- `i_activatable.hpp` — интерфейс `IActivatable`: включить и выключить систему, узнать стоимость включения. Только чисто виртуальные методы и виртуальный деструктор.
- `life_support_module.*`, `defense_module.*` — множественное наследование: `BaseModule` + `IActivatable`. В `DefenseModule` невиртуальный `GetKind()` скрывает версию базового класса (раннее связывание).
- `storage_module.*` — склад деталей `StorageModule`: отсек без `IActivatable`, на нём виден `dynamic_cast`.
- `ration_policy.hpp` — объект поведения `IRationPolicy` и две реализации: `NormalRation`, `EmergencyRation`.
- `space_station.*` — станция хранит правило пайка в `std::unique_ptr<IRationPolicy>`: задаётся в конструкторе (статическое конфигурирование) и меняется `SetRationPolicy` (динамическое).
- `station_errors.hpp` — исключения: `StationError` (наследник `std::runtime_error`), `ModuleDestroyed`, `NotEnoughResource`. Проверки правил, которые в ЛР 4 печатали сообщение, теперь бросают их.
- Деструкторы и перемещающие операции помечены `noexcept`.
- `main.cpp` — демонстрация всех пунктов задания.

Без изменений с ЛР 4: `power_circuit.*`, `ship_signal.*`.

## Сборка и запуск (из папки `lab-05/cpp`)

MSVC (Developer Command Prompt for Visual Studio):

```
cl /std:c++17 /EHsc /W4 *.cpp /Fe:lab05.exe
lab05.exe
```

GCC / MinGW:

```
g++ -std=c++17 -Wall -Wextra *.cpp -o lab05
./lab05
```
