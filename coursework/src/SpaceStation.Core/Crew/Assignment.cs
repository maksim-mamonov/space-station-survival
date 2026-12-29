namespace SpaceStationSurvival;

/// <summary>
/// Задание на сутки: ровно один из пяти вариантов, у каждого свои данные
/// (в C++ это был бы std::variant).
/// </summary>
public abstract record Assignment;

public sealed record Rest : Assignment;

public sealed record WorkIn(BaseModule Module) : Assignment;

public sealed record RepairOf(BaseModule Module) : Assignment;

public sealed record Treatment : Assignment;

public sealed record GoOutside(Zone Zone) : Assignment;
