# ЛР 6, часть 2. Статический полиморфизм на C#

Часть 1 (C++), перенесённая на C#: перегрузка методов, операторы, доступ `internal`
вместо дружественных функций, обобщённый метод и обобщённый класс.

## Что нового

- `ModuleSearch.cs` — перегруженный метод `FindModule`: по имени (`string`) и по номеру (`int`).
- `Supplies.cs` — `readonly record struct Supplies`: операторы `+`, `-`, `*` (в обе стороны); `==`, `!=`, `Equals`, `GetHashCode` создаёт `record struct`, составные `+=`, `-=`, `*=` C# выводит сам.
- `BaseModule.cs` — `==` и `!=` поверх `Equals`/`GetHashCode` из ЛР 4; `internal` свойство `RepairsDone`.
- `MaintenanceLog.cs` — журнал обслуживания читает `internal`-свойство отсека: ближайший аналог `friend`.
- `Reserve.cs` — обобщённый метод `DaysLeft<T>` с ограничением `where T : INumber<T>`.
- `ModuleGroup.cs` — обобщённый класс `ModuleGroup<T> where T : IActivatable` с обобщённым методом `TakeAll<U>() where U : T`.
- `Program.cs` — демонстрация; недопустимые вызовы оставлены закомментированными.

Сравнение (`CompareTo` из ЛР 5) и вывод (`ToString` из ЛР 3) не менялись.

## Сборка и запуск

Нужен .NET SDK 10 (ставится вместе с нагрузкой «Разработка классических приложений .NET» в Visual Studio 2026) или новее. Команды выполняются из корня репозитория:

```
dotnet build lab-06/csharp
dotnet run --project lab-06/csharp
```

Если в консоли Windows вместо русских букв вопросительные знаки, перед запуском выполните `chcp 65001`.
