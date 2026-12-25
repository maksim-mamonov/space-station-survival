# ЛР 7, часть 2. Контейнеры, LINQ и лямбда-выражения в C#

Часть 1 (C++), перенесённая на C#: коллекции .NET вместо контейнеров STL, методы коллекций
и LINQ вместо алгоритмов, делегаты вместо `std::function`.

## Что нового

- `ModuleRegistry.cs` — `List<BaseModule>` с отсеками всех видов: `Sort`, `Find`, `MinBy`, `MaxBy`, `Any`, `Where`, `Select`, `RemoveAll`.
- `Expedition.cs` — массив с добычей по зонам, `ReadOnlySpan<Supplies>` в методе `Total`, `SortedDictionary` в журнале добычи `LootLog`.
- `Survivor.cs`, `ShipSignal.cs` — записи (`record`) выжившего и сигнала корабля; очередь кораблей — `LinkedList<ShipSignal>`.
- `ShipVisit.cs` — вместо `std::variant`: `abstract record ShipVisit`, три наследника и `switch`.
- `RationCalculator.cs` — правило пайка в свойстве `Func<int, Supplies>`.
- `Program.cs` — демонстрация по пунктам задания; вместо обобщённой лямбды — обобщённый метод `PrintAll<T>`.

## Сборка и запуск

Нужен .NET SDK 10 (ставится вместе с нагрузкой «Разработка классических приложений .NET» в Visual Studio 2026) или новее. Команды выполняются из корня репозитория:

```
dotnet build lab-07/csharp
dotnet run --project lab-07/csharp
```

Если в консоли Windows вместо русских букв вопросительные знаки, перед запуском выполните `chcp 65001`.
