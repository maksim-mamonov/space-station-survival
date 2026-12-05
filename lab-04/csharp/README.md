# ЛР 4, часть 2. Иерархия отсеков на C#

Иерархия из части 1, перенесённая на C# (язык курсового проекта): абстрактный класс
`BaseModule` и наследники `LifeSupportModule` и `DefenseModule` (`sealed`).

## Файлы

- `BaseModule.cs` — абстрактный отсек: `abstract` свойство `EnergyUsage` и метод `Clone()`, виртуальный `Describe()`, protected-конструкторы, protected `Header()`, `EnsureOperational()` и свойство `Circuit`, статический генератор серийных номеров, `ShallowCopy()` через `MemberwiseClone()`, `Equals`/`GetHashCode` по серийному номеру.
- `LifeSupportModule.cs` — модуль жизнеобеспечения: `: base(...)`, `: this(...)`, конструктор копирования, `Describe()` с вызовом `base.Describe()`.
- `DefenseModule.cs` — защитный отсек (`sealed`): `Describe()` без вызова базового, `DeepCopy()` через `MemberwiseClone()` с заменой контура.
- `PowerCircuit.cs` — энергоконтур отсека (вложенный объект для копий).
- `OxygenTank.cs`, `SpaceStation.cs` — баллон и станция из ЛР 3.
- `Program.cs` — демонстрация; директивы `using static System.Console` и псевдоним `ModuleList`.

## Сборка и запуск

Нужен .NET SDK 10 (ставится вместе с нагрузкой «Разработка классических приложений .NET» в Visual Studio 2026) или новее. Команды выполняются из корня репозитория:

```
dotnet build lab-04/csharp
dotnet run --project lab-04/csharp
```

Если в консоли Windows вместо русских букв вопросительные знаки, перед запуском выполните `chcp 65001`.
