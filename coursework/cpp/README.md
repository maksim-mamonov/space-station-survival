# Space Station Survival (C++)

Курсовой проект по ООП, версия на C++20. Та же пошаговая консольная игра, что и в версии на C#
(ветка `coursework`): те же правила, экраны, показательная партия и проверки.

## Запуск

Visual Studio 2026: открыть `coursework/cpp/SpaceStationSurvival.sln`, запускаемый проект —
`SpaceStationGame`. Управление — числа и Enter, правила есть в самой игре (пункт «Как играть»).

GCC 13+ или MinGW, из папки `coursework/cpp`:

```
g++ -std=c++20 -O2 -Wall -Wextra -Isrc/core -Isrc/game $(find src -name "*.cpp") -o game
g++ -std=c++20 -O2 -Wall -Wextra -Isrc/core -Itests $(find src/core tests -name "*.cpp") -o tests_app
```

Показательная партия, которую ведёт компьютер (число — зерно случайности):

```
SpaceStationSurvival.exe --demo 7
```

## Проверки

Проект `SpaceStationTests`: 22 проверки правил, сценариев с кораблями, сохранения и загрузки,
а также по 500 партий компьютерного игрока на каждой сложности. Внешние библиотеки не используются.

При одинаковом зерне версии на C++ и C# играют одинаковые партии: совпадают журнал, исход и очки.

## Устройство

| Папка | Что внутри |
|---|---|
| `src/core` | правила игры, без обращений к консоли |
| `modules/` | `BaseModule` и отсеки: реактор, жизнеобеспечение, оранжерея, медотсек, защита, склад |
| `crew/` | выживший, задания (`std::variant`), правило пайка, экспедиция |
| `ships/` | `Ship` и корабли: пираты, торговец, спасательный челнок |
| `events/` | случайные происшествия |
| `engine/` | `GameSession` (суточный цикл), сложность, сборка станции, компьютерный игрок |
| `persistence/` | сохранение партии и рекордов в текстовые файлы |
| `src/game` | меню и экраны, `platform.*` — всё, что зависит от операционной системы |
| `tests` | проверки |

## Темы курса в коде

- Наследование: `BaseModule` → `ProductionModule` → `ReactorModule`, `Ship`, `GameEvent`; два базовых класса у `DefenseModule` (`BaseModule` и интерфейс `IActivatable`).
- Полиморфизм: `Produce`, `GetActions`, `Apply` вызываются через базовый класс; варианты `Assignment` разбирает `std::visit`.
- Шаблоны: `SpaceStation::Find<T>`, `IRandomSource::Pick`, `Survivor::IsDoing<T>`, `MakeModules<...>`, `MakeEvents<...>`, `Overloaded`.
- Делегирование: правило пайка `IRationPolicy`, действия кораблей `ShipAction` со `std::function`.
- Перегрузка операторов: `Supplies`, `BaseModule`.
- Владение: `std::unique_ptr`, ни одного `new` и `delete`.

Сохранение и рекорды лежат в `%LOCALAPPDATA%\SpaceStationSurvivalCpp`.
