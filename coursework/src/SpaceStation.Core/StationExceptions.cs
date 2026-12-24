namespace SpaceStationSurvival;

/// <summary>Нарушение правил игры. Интерфейс показывает сообщение игроку, игра продолжается.</summary>
public class StationException : Exception
{
    public StationException(string message) : base(message)
    {
    }
}

/// <summary>Правило: отсек в состоянии «Разрушен» не работает до полного восстановления.</summary>
public class ModuleDestroyedException : StationException
{
    public ModuleDestroyedException(string moduleName)
        : base($"отсек «{moduleName}» разрушен и не работает до полного восстановления")
    {
    }
}

/// <summary>Правило: действие требует ресурса, а на станции его меньше, чем нужно.</summary>
public class NotEnoughResourceException : StationException
{
    public NotEnoughResourceException(string resource, int required, int available)
        : base($"не хватает ресурса «{resource}»: нужно {required}, в наличии {available}")
    {
        Resource = resource;
    }

    public string Resource { get; }
}
