# ЛР 5, часть 2. Полиморфизм на C#

Часть 1 (C++), перенесённая на C#: интерфейс включаемой системы, склад, правило пайка
как объект поведения и исключения предметной области.

## Что нового

- `IActivatable.cs` — интерфейс (`interface`) включаемой системы.
- `LifeSupportModule.cs`, `DefenseModule.cs` — `class X : BaseModule, IActivatable`: один базовый класс и интерфейс. В `DefenseModule` метод `Kind()` скрыт словом `new` (раннее связывание), `Describe()` — `override` (позднее).
- `StorageModule.cs` — склад деталей без `IActivatable`; на нём видны `is` и `as`.
- `BaseModule.cs` — `IComparable<BaseModule>`: очередь ремонта, сначала самые повреждённые; `Repair`, `TakeDamage`, `EnsureOperational` бросают исключения.
- `RationPolicy.cs` — объект поведения `IRationPolicy`, реализации `NormalRation` и `EmergencyRation`. `SpaceStation` получает правило в конструкторе и меняет его через свойство `RationPolicy`.
- `StationExceptions.cs` — `StationException` (наследник `Exception`), `ModuleDestroyedException`, `NotEnoughResourceException`.
- `Program.cs` — демонстрация, в том числе блок `finally` (запись в журнал после встречи с пиратами).

## Сборка и запуск

Нужен .NET SDK 10 (ставится вместе с нагрузкой «Разработка классических приложений .NET» в Visual Studio 2026) или новее. Команды выполняются из корня репозитория:

```
dotnet build lab-05/csharp
dotnet run --project lab-05/csharp
```

Если в консоли Windows вместо русских букв вопросительные знаки, перед запуском выполните `chcp 65001`.
