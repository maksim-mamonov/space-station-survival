namespace SpaceStationLab;

/// <summary>Общий класс ошибок предметной области: нарушение правил станции.</summary>
public class StationException : Exception
{
    public StationException(string message) : base(message)
    {
    }
}

/// <summary>Правило: отсек в состоянии «Разрушен» не работает до восстановления.</summary>
public class ModuleDestroyedException : StationException
{
    public ModuleDestroyedException(string moduleName, string action)
        : base($"{action} невозможен(-на): отсек «{moduleName}» разрушен и не работает до ремонта")
    {
    }
}

/// <summary>Правило: действие требует ресурса, а на станции его меньше, чем нужно.</summary>
public class NotEnoughResourceException : StationException
{
    public NotEnoughResourceException(string resource, double required, double available)
        : base($"не хватает ресурса «{resource}»: нужно {required}, в наличии {available}")
    {
        Resource = resource;
        Shortage = required - available;
    }

    public string Resource { get; }

    public double Shortage { get; }
}
